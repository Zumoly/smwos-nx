// smwos-nx (2026-12-31): a monitor for the webs that stay on Spider-Man (docs/smwos-notes.md). It only reads the game's
// memory and logs "[webmon]" lines. tools/smwos_webmon_inserts.py puts the calls into the generated code.
// Every strand the game draws is a polytube entity: built by 82585DE8, destroyed by 82585F08. +4 its handle, +8 its name's
// hash, +10 its matrix, +14 flags (0x200 shown, 1 deleted), +18 flags (0x1000: not shown all the same), +C0/+C4 its points
// (12 bytes each). The web shooter (controller +54C): +8 its script instance, +14 kill_webs, +18 kill_web, +1C fire_web_adv.
#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <rex/cvar.h>
#include <rex/logging.h>

REXCVAR_DEFINE_BOOL(smwos_web_monitor, true, "Smwos", "Log the web strands on Spider-Man and the calls that fire and remove them");

namespace {
uint8_t* g_base = nullptr;
struct Strand {
  bool shown = false, logged = false;  // logged: its "shown" line was written
  double since = 0, next = 0;          // shown since; when to report it again
  uint32_t frames_near = 0;
};
std::mutex g_mutex;
std::unordered_map<uint32_t, Strand> g_strands;
uint32_t g_lines = 0, g_dropped = 0, g_built = 0, g_gone = 0;
double g_window = 0;

double Now() {
  static const auto t0 = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}
bool Good(uint32_t a) { return a >= 0x10000u && !(a & 3) && (a < 0x7F000000u || a >= 0x82000000u); }
uint32_t Load(uint32_t a) {
#if defined(_WIN32)
  if (a >= 0xE0000000u) a += 0x1000u;
#endif
  uint32_t v;
  std::memcpy(&v, g_base + a, 4);
  return __builtin_bswap32(v);
}
float LoadF(uint32_t a) { return std::bit_cast<float>(Load(a)); }
struct Vec { float x = 0, y = 0, z = 0; };
Vec LoadV(uint32_t a) { return {LoadF(a), LoadF(a + 4), LoadF(a + 8)}; }
float Far(const Vec& a, const Vec& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

bool Room(double now) {  // at most 80 lines in 5 s
  if (now - g_window >= 5) {
    if (g_dropped) REXLOG_INFO("[webmon] {} lines left out in 5 s", g_dropped);
    g_window = now, g_lines = 0, g_dropped = 0;
  }
  if (g_lines >= 80) return ++g_dropped, false;
  return ++g_lines, true;
}
bool On(uint8_t* base) { g_base = base; return REXCVAR_GET(smwos_web_monitor); }

uint32_t Player() {
  const uint32_t game = Load(0x82F51288);
  const uint32_t p = Good(game) ? Load(game + 288) : 0;
  return Good(p) ? p : 0;
}
uint32_t Component(uint32_t entity, int id) {
  const uint32_t holder = Load(entity + 28);
  if (!Good(holder)) return 0;
  const uint32_t mask = Load(holder + 40), array = Load(holder + 8);
  if (!(mask >> id & 1) || !Good(array)) return 0;
  const uint32_t c = Load(array + 4 * std::popcount(mask & ((1u << id) - 1)));
  return Good(c) ? c : 0;
}
bool Shown(uint32_t s) { return (Load(s + 0x14) & 0x201u) == 0x200u && !(Load(s + 0x18) & 0x1000u); }
uint32_t Points(uint32_t s, Vec& first, Vec& last) {
  const uint32_t a = Load(s + 0xC0), b = Load(s + 0xC4);
  if (!Good(a) || b <= a || b - a > 12 * 400) return 0;
  const uint32_t n = (b - a) / 12;
  Vec at{};
  if (const uint32_t m = Load(s + 0x10); Good(m)) at = LoadV(m + 48);
  first = LoadV(a), last = LoadV(a + 12 * (n - 1));
  first = {first.x + at.x, first.y + at.y, first.z + at.z}, last = {last.x + at.x, last.y + at.y, last.z + at.z};
  return n;
}
std::string Describe(uint32_t s, const Vec& player) {
  Vec a, b;
  const uint32_t n = Points(s, a, b);
  char t[256];
  std::snprintf(t, sizeof t, "%08X handle %08X name %08X flags %08X %08X, %u points (%.1f %.1f %.1f)-(%.1f %.1f %.1f), %.1f and %.1f m from him",
                s, Load(s + 4), Load(s + 8), Load(s + 0x14), Load(s + 0x18), n, a.x, a.y, a.z, b.x, b.y, b.z, Far(a, player), Far(b, player));
  return t;
}

void Strands(double now, const Vec& player) {
  std::lock_guard lock(g_mutex);
  uint32_t shown = 0, on_him = 0;
  for (auto& [s, w] : g_strands) {
    const bool is = Shown(s);
    if (!is) {
      if (w.shown && w.logged && Room(now)) REXLOG_INFO("[webmon] strand {:08X} hidden after {:.2f} s", s, now - w.since);
      w = {};
      continue;
    }
    ++shown;
    if (!w.shown) w.shown = true, w.since = now, w.next = 4;
    Vec a, b;
    const bool near_him = Points(s, a, b) && std::min(Far(a, player), Far(b, player)) < 4.0f;
    if (!near_him) { w.frames_near = 0; continue; }
    ++on_him, ++w.frames_near;
    if (!w.logged && Room(now)) {
      w.logged = true;
      REXLOG_INFO("[webmon] strand on him: {}", Describe(s, player));
    }
    if (now - w.since >= w.next && Room(now)) {
      w.next = now - w.since + 10;
      REXLOG_INFO("[webmon] STILL ON HIM after {:.1f} s ({} frames near): {}", now - w.since, w.frames_near, Describe(s, player));
      std::string t;
      char h[12];
      for (uint32_t i = 0; i < 0x1A8; i += 4) std::snprintf(h, sizeof h, " %08X", Load(s + i)), t += h;
      REXLOG_INFO("[webmon]   words{}", t);
    }
  }
  static double report = 0;
  if (now - report >= 10) {
    report = now;
    REXLOG_INFO("[webmon] {} strands ({} built, {} destroyed), {} shown, {} on him", g_strands.size(), g_built, g_gone, shown, on_him);
  }
}

// The shooter's own list of webs, as the script keeps it.
void Shooter(double now, uint32_t player) {
  static uint32_t last_handles[4] = {};
  static std::unordered_map<uint32_t, double> listed;
  const uint32_t c = Component(player, 11);
  if (!c) return;
  const uint32_t s = c + 0x54C, inst = Load(s + 8);
  const uint32_t h[4] = {inst, Load(s + 0x14), Load(s + 0x18), Load(s + 0x1C)};
  if (std::memcmp(h, last_handles, sizeof h) != 0) {
    std::memcpy(last_handles, h, sizeof h);
    REXLOG_INFO("[webmon] shooter {:08X} script {:08X} kill_webs {:08X} kill_web {:08X} fire {:08X}", s, h[0], h[1], h[2], h[3]);
  }
  if (!Good(inst)) return;
  const uint32_t d = Load(inst + 8), v = Good(d) ? Load(d + 8) : 0;
  const uint32_t a = Good(v) ? Load(v + 4) : 0, b = Good(v) ? Load(v + 8) : 0;
  std::vector<uint32_t> in;
  if (Good(a) && b >= a && b - a <= 12 * 64)
    for (uint32_t p = a; p + 12 <= b; p += 12)
      if (const uint32_t e = Load(p); Good(e)) in.push_back(e);
  const auto words = [](uint32_t e) {
    std::string t;
    const uint32_t q = Load(e + 8);
    char w[12];
    if (Good(q)) for (uint32_t i = 0; i < 16; ++i) std::snprintf(w, sizeof w, " %08X", Load(q + 4 * i)), t += w;
    return t;
  };
  for (uint32_t e : in)
    if (listed.emplace(e, now).second && Room(now)) REXLOG_INFO("[webmon] web {:08X} on the list ({} there):{}", e, in.size(), words(e));
  for (auto i = listed.begin(); i != listed.end();) {
    if (std::find(in.begin(), in.end(), i->first) != in.end()) { ++i; continue; }
    if (Room(now)) REXLOG_INFO("[webmon] web {:08X} off the list after {:.2f} s ({} left)", i->first, now - i->second, in.size());
    i = listed.erase(i);
  }
}
}  // namespace

void smwos_webmon_built(uint8_t* base, uint32_t s) {
  if (!On(base)) return;
  std::lock_guard lock(g_mutex);
  g_strands[s] = {}, ++g_built;
}
void smwos_webmon_gone(uint8_t* base, uint32_t s) {
  if (!On(base)) return;
  const double now = Now();
  std::lock_guard lock(g_mutex);
  const auto i = g_strands.find(s);
  if (i == g_strands.end()) return;
  if (i->second.shown && i->second.logged && Room(now)) REXLOG_INFO("[webmon] strand {:08X} destroyed, shown for {:.2f} s", s, now - i->second.since);
  g_strands.erase(i), ++g_gone;
}
// what: 0 fire_web_adv called, 1 its web's id, 2 kill_web, 3 kill_webs, 4 the wall run fires (state), 5 the wall run ends
void smwos_webmon_event(uint8_t* base, int what, uint32_t a, uint32_t b, double f) {
  if (!On(base)) return;
  switch (what) {
    case 0: REXLOG_INFO("[webmon] fire: shooter {:08X} hand {}", a, b); break;
    case 1: REXLOG_INFO("[webmon] fired: id {:08X}", a); break;
    case 2: REXLOG_INFO("[webmon] kill_web: shooter {:08X} id {:08X} time {:.2f} handle {:08X}", a, b, f, Load(a + 0x18)); break;
    case 3: REXLOG_INFO("[webmon] kill_webs: shooter {:08X} time {:.2f}", a, f); break;
    case 4:
      if (const uint32_t n = Load(a + 0x78)) REXLOG_INFO("[webmon] wall run {:08X}: to fire {}, ids before {:08X} {:08X}", a, n, Load(a + 0x84), Load(a + 0x88));
      break;
    case 5: REXLOG_INFO("[webmon] wall run {:08X} ends: ids {:08X} {:08X}, to fire {}", a, Load(a + 0x84), Load(a + 0x88), Load(a + 0x78)); break;
  }
}
void smwos_webmon_frame() {  // the game's main thread, once a frame
  if (!g_base || !REXCVAR_GET(smwos_web_monitor)) return;
  const uint32_t player = Player();
  const uint32_t m = player ? Load(player + 12) : 0;
  if (!Good(m)) return;
  const double now = Now();
  const Vec at = LoadV(m + 48);
  Strands(now, at);
  Shooter(now, player);
}

// Not the webs: a guard for render/draw.cpp's GetStreamSource, here so that no line of that file moves (its PGO profile goes
// by line). The game rebuilds buffer headers in scratch memory (as its index buffers' headers, see
// D3DDevice_DrawIndexedVertices_hook): read by the render thread a header may hold float data (PC crashes reading 0x3F951F20,
// 0x39660520, 0x396004D0). No vertex buffer lies at 0x20000000-0x7EFFFFFF: the fetch constant's own address is used then.
namespace renut::gpu {
bool StaleVertexHeader(uint32_t stream, uint32_t address, uint32_t size_word, uint32_t gpu_address, uint32_t gpu_base) {
  if (address < 0x20000000u || address >= 0x7F000000u) [[likely]] return false;
  static uint32_t logged = 0;
  if (gpu_address >= gpu_base && gpu_address - gpu_base < (size_word & 0x3FFFFFCu) && logged++ < 8)
    REXLOG_WARN("[smwos] stream {}: a vertex buffer header holds {:08X} {:08X}, not an address: the fetch constant's {:08X} is read",
                stream, address, size_word, gpu_address);
  return true;
}
}  // namespace renut::gpu
