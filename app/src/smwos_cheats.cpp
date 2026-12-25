// smwos-nx (2026-12-23, the user: "Work on some cheats list"): cheats, as rows of the game menu (A+B+X+Y+L+R) and keys of
// webshadows.toml. All off by default; every one is live. The generated functions call in at four places
// (tools/smwos_cheats_inserts.py):
//   sub_828A8828  the game's update, once a frame, f1 = seconds: the tick, and the game speed (f1 scaled)
//   sub_8256E1D0  sets a character's health: (health component, new value): scripts and respawns
//   sub_82591BF0  a hit: before it decides if the hit kills, r27 the health component, r19 the new value, r16 who hit
//   sub_82519CB8  adds experience: (experience component, f1 = points; a purchase passes a negative number)
// Game memory (big-endian): the game object is at 82F51288, +288 the player. An entity's +28 holds its components (+40 a
// bit for each id, +8 the array): 0 health (+180 now, +184 minimum, +188 maximum), 11 the player's controller, whose +980 is
// Spider Reflexes (+28 the meter, 0 to 1). 82F4F4CC is the upgrade manager: +4 how many, +8 the array; an upgrade's +160
// is its state (3 bought, 2 lent), +168 the state before. The game lends upgrades itself in its first mission.
#include "smwos_cheats.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <bitset>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>

#include "game_menu.h"

REXCVAR_DEFINE_BOOL(cheat_invulnerable, false, "Cheats", "Spider-Man takes no damage and his health stays full");
REXCVAR_DEFINE_BOOL(cheat_spider_reflexes, false, "Cheats", "The Spider Reflexes meter never runs down");
REXCVAR_DEFINE_BOOL(cheat_all_upgrades, false, "Cheats", "All combat and movement upgrades are lent while this is on");
REXCVAR_DEFINE_INT32(cheat_damage, 1, "Cheats", "Spider-Man's hits do this many times the damage (1000: one hit)").range(1, 1000);
REXCVAR_DEFINE_INT32(cheat_experience, 1, "Cheats", "Experience points earned, times this").range(1, 100);
REXCVAR_DEFINE_INT32(cheat_game_speed, 100, "Cheats", "The game's speed in percent (100: normal)").range(10, 200);
REXCVAR_DEFINE_BOOL(cheats_log, false, "Cheats", "Test aid: log the player's state each second and every change of health");

REX_EXTERN(__imp__sub_828526B8);  // (upgrade manager, index): lends an upgrade

std::atomic<uint32_t> g_smwos_cheats_watch{0};  // the health and experience hooks have something to do

namespace smwos::cheats {
namespace {

// The generated code's own mapping (renut_pch.h, REX_RAW_ADDR): Windows has the last view a page further on.
template <typename T>
T* Host(T* base, uint32_t a) { 
#if defined(_WIN32)
  if (a >= 0xE0000000u) a += 0x1000u;
#endif
  return base + a;
}

uint32_t Load(const uint8_t* base, uint32_t a) {
  uint32_t v;
  std::memcpy(&v, Host(base, a), 4);
  return __builtin_bswap32(v);
}
void Store(uint8_t* base, uint32_t a, uint32_t v) {
  v = __builtin_bswap32(v);
  std::memcpy(Host(base, a), &v, 4);
}

uint32_t Player(const uint8_t* base) {
  const uint32_t game = Load(base, 0x82F51288);
  return game ? Load(base, game + 288) : 0;
}
uint32_t Component(const uint8_t* base, uint32_t entity, int id) {
  const uint32_t holder = entity ? Load(base, entity + 28) : 0;
  if (!holder) return 0;
  const uint32_t mask = Load(base, holder + 40);
  if (!(mask >> id & 1)) return 0;
  const uint32_t array = Load(base, holder + 8);
  return array ? Load(base, array + 4 * std::popcount(mask & ((1u << id) - 1))) : 0;
}

// What this port has lent, to be taken back when the cheat goes off (the game thread only).
std::bitset<256> g_lent;
uint32_t g_lent_manager = 0;

void Upgrades(PPCContext& ctx, uint8_t* base, bool on) {
  const uint32_t manager = Load(base, 0x82F4F4CC);
  if (manager != g_lent_manager) {
    g_lent.reset();
    g_lent_manager = manager;
  }
  if (!manager || (!on && g_lent.none())) return;
  const uint32_t count = std::min<uint32_t>(Load(base, manager + 4), 256);
  const uint32_t array = Load(base, manager + 8);
  if (!array) return;
  const PPCContext saved = ctx;
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t upgrade = Load(base, array + 4 * i);
    if (!upgrade) continue;
    const uint32_t state = Load(base, upgrade + 160);
    if (on && state != 2 && state != 3) {
      ctx.r3.u64 = manager;
      ctx.r4.u64 = i;
      __imp__sub_828526B8(ctx, base);
      g_lent.set(i);
    } else if (!on && g_lent[i] && state == 2) {
      Store(base, upgrade + 160, Load(base, upgrade + 168));
    }
  }
  const auto fpscr = ctx.fpscr;  // mirrors the processor's own mode: not put back
  ctx = saved;
  ctx.fpscr = fpscr;
  if (!on) g_lent.reset();
}

}  // namespace

// Before the game's update of a frame.
void Tick(PPCContext& ctx, uint8_t* base) {
  static uint32_t frame = 0;
  ++frame;
  const bool invulnerable = REXCVAR_GET(cheat_invulnerable), log = REXCVAR_GET(cheats_log);
  const uint32_t watch = (invulnerable ? 1u : 0u) | (REXCVAR_GET(cheat_damage) > 1 ? 2u : 0u) |
                         (REXCVAR_GET(cheat_experience) > 1 ? 4u : 0u) | (log ? 8u : 0u);
  g_smwos_cheats_watch.store(watch, std::memory_order_relaxed);
  const uint32_t player = Player(base);
  const uint32_t health = Component(base, player, 0), control = Component(base, player, 11);
  if (invulnerable && health) {
    const int32_t now = int32_t(Load(base, health + 180)), most = int32_t(Load(base, health + 188));
    if (now > 0 && now < most) Store(base, health + 180, uint32_t(most));  // not the dead: the game is reloading
  }
  if (REXCVAR_GET(cheat_spider_reflexes) && control)
    Store(base, control + 980 + 28, std::bit_cast<uint32_t>(1.0f));
  if (control && frame % 30 == 0) Upgrades(ctx, base, REXCVAR_GET(cheat_all_upgrades));
  if (const int32_t speed = REXCVAR_GET(cheat_game_speed); speed != 100) ctx.f1.f64 = float(ctx.f1.f64 * speed / 100.0);
  if (log && frame % 30 == 0)
    REXLOG_INFO("[cheats] watch {:X} player {:08X} health {}/{} reflexes {:.2f} active {} lent {} step {:.4f}", watch, player,
                health ? int32_t(Load(base, health + 180)) : -1, health ? int32_t(Load(base, health + 188)) : -1,
                control ? std::bit_cast<float>(Load(base, control + 1008)) : -1.0f,
                control ? *Host(base, control + 1016) : 0, g_lent.count(), ctx.f1.f64);
}

// Before a script or a respawn sets a character's health: r3 its health component, r4 the new value.
void Health(PPCContext& ctx, uint8_t* base) {
  const uint32_t watch = g_smwos_cheats_watch.load(std::memory_order_relaxed);
  const bool mine = ctx.r3.u32 == Component(base, Player(base), 0);
  const int32_t was = int32_t(Load(base, ctx.r3.u32 + 180)), asked = ctx.r4.s32;
  if (mine && (watch & 1) && was > 0 && asked < was) ctx.r4.s64 = was;
  if (watch & 8)
    REXLOG_INFO("[cheats] health of {:08X}{} set: {} to {} (asked {})", ctx.r3.u32, mine ? " (Spider-Man)" : "", was,
                ctx.r4.s32, asked);
}

// In a hit, before the game looks if it kills: r27 the health component, r19 the health left, r16 who hit (0: nobody).
void Hit(PPCContext& ctx, uint8_t* base) {
  const uint32_t watch = g_smwos_cheats_watch.load(std::memory_order_relaxed);
  const uint32_t player = Player(base), health = ctx.r27.u32;
  if (!player) return;
  const bool mine = health == Component(base, player, 0);
  const int32_t was = int32_t(Load(base, health + 180)), left = ctx.r19.s32;
  if (left < was && was > 0) {
    if (mine) {
      if (watch & 1) ctx.r19.s64 = was;
    } else if ((watch & 2) && ctx.r16.u32 == player) {
      int64_t now = std::max<int64_t>(int64_t(was) - int64_t(was - left) * REXCVAR_GET(cheat_damage), -100000);
      // Not past a floor the game has set (a boss's stage: +184), unless the plain hit goes there too.
      const int32_t floor = int32_t(Load(base, health + 184));
      if (floor > 0 && left >= floor) now = std::max<int64_t>(now, floor);
      ctx.r19.s64 = now;
    }
  }
  if (watch & 8)
    REXLOG_INFO("[cheats] hit on {:08X}{}: {} to {} (the game's {}), by {:08X}{}", health, mine ? " (Spider-Man)" : "", was,
                ctx.r19.s32, left, ctx.r16.u32, ctx.r16.u32 == player ? " (Spider-Man)" : "");
}

void Experience(PPCContext& ctx) {
  const uint32_t watch = g_smwos_cheats_watch.load(std::memory_order_relaxed);
  const double points = ctx.f1.f64;
  if ((watch & 4) && points > 0.0) ctx.f1.f64 = points * REXCVAR_GET(cheat_experience);
  if (watch & 8) REXLOG_INFO("[cheats] experience {} (asked {})", ctx.f1.f64, points);
}

namespace {
using Setting = blur::GameMenuDialog::Setting;

void Rows(std::vector<Setting>& rows, int language, const std::string&) {
  const bool fr = language == 1;  // French; the other languages show English
  const auto add = [&](const char* key, const char* en, const char* french, const char* help, const char* help_fr,
                       std::vector<blur::GameMenuDialog::Choice> choices) {
    Setting s;
    s.label = std::string(fr ? "Triche : " : "Cheat: ") + (fr ? french : en);
    s.key = key;
    s.help = fr ? help_fr : help;
    s.always_in_file = false;
    s.choices = std::move(choices);
    s.default_choice = 0;
    rows.push_back(std::move(s));
  };
  const char* off = fr ? "Non" : "Off";
  const char* on = fr ? "Oui" : "On";
  const auto off_on = [&] { return std::vector<blur::GameMenuDialog::Choice>{{off, "false", "false"}, {on, "true", "true"}}; };
  add("cheat_invulnerable", "no damage", "invincible", "Spider-Man takes no damage. Turn it off if a mission waits for him to be hurt.",
      "Spider-Man ne subit aucun dégât. À désactiver si une mission attend qu'il soit blessé.", off_on());
  add("cheat_spider_reflexes", "endless Spider Reflexes", "réflexes d'araignée sans fin", "The Spider Reflexes meter stays full.",
      "La jauge des réflexes d'araignée reste pleine.", off_on());
  add("cheat_all_upgrades", "all upgrades", "toutes les améliorations",
      "Every upgrade is lent while this is on, and taken back when it goes off. Bought ones stay.",
      "Toutes les améliorations sont prêtées tant que c'est activé. Celles achetées restent.", off_on());
  add("cheat_damage", "Spider-Man's strength", "force de Spider-Man", "How hard his hits land.", "La puissance de ses coups.",
      {{"x1", "1", "1"}, {"x2", "2", "2"}, {"x5", "5", "5"}, {fr ? "Un seul coup" : "One hit", "1000", "1000"}});
  add("cheat_experience", "experience", "expérience", "Experience points earned, multiplied. They are saved with the game.",
      "Points d'expérience gagnés, multipliés. Ils sont sauvegardés avec la partie.",
      {{"x1", "1", "1"}, {"x2", "2", "2"}, {"x5", "5", "5"}, {"x10", "10", "10"}});
  add("cheat_game_speed", "game speed", "vitesse du jeu", "Slow motion or fast forward for the whole game.",
      "Ralenti ou accéléré pour tout le jeu.",
      {{"100 %", "100", "100"}, {"75 %", "75", "75"}, {"50 %", "50", "50"}, {"25 %", "25", "25"}, {"150 %", "150", "150"}});
}
}  // namespace

void Register() { blur::SetGameMenuRows(&Rows); }

}  // namespace smwos::cheats

void smwos_cheats_tick(PPCContext& ctx, uint8_t* base) { smwos::cheats::Tick(ctx, base); }
void smwos_cheats_health(PPCContext& ctx, uint8_t* base) { smwos::cheats::Health(ctx, base); }
void smwos_cheats_hit(PPCContext& ctx, uint8_t* base) { smwos::cheats::Hit(ctx, base); }
void smwos_cheats_experience(PPCContext& ctx) { smwos::cheats::Experience(ctx); }
