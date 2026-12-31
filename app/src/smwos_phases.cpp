// smwos-nx (2026-12-25): see smwos_phases.h. One log line every 10 s: the longest calls of the game's frame, ms a frame.
#include "smwos_phases.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include <rex/cvar.h>
#include <rex/logging.h>

REXCVAR_DEFINE_BOOL(smwos_phase_log, true, "Smwos", "Log the game's own subsystems' time a frame every 10 s");
REXCVAR_DEFINE_INT32(smwos_phase_log_s, 10, "Smwos", "Seconds between two of those lines").range(1, 600);

REXCVAR_DEFINE_BOOL(smwos_main_thread_first, false, "Smwos",
                    "Switch: the game's main thread at priority 0x3A, above the sound mixer and the job workers (0x3B)");
REXCVAR_DEFINE_INT32(smwos_ab_test_s, 0, "Smwos",
                     "Switch, a test: every so many seconds the next of four settings (switch_smart_nap off / on, then "
                     "smwos_main_thread_first too), each named in the phases log line. 0: off").range(0, 600);

SmwosPhase g_smwos_phases[160];

extern "C" void RexProgressBump();
void smwos_job_group_done() { RexProgressBump(); }  // sub_82963600: the last running job of a group has finished

#if defined(__SWITCH__)
extern "C" {
bool RexSwitchSetCurrentThreadPriorityOk(int priority);
extern std::atomic<int> g_rex_smart_nap_override;
}
#endif
namespace {
int g_mode = -1;  // the test's setting: bit 0 the naps, bit 1 the priority; -1 no test
void ApplyThreads(bool next) {  // on the main thread
#if defined(__SWITCH__)
  const bool test = REXCVAR_GET(smwos_ab_test_s) > 0;
  if (!test) g_mode = -1;
  else if (next || g_mode < 0) g_mode = (g_mode + 1) & 3;
  g_rex_smart_nap_override.store(test ? g_mode & 1 : -1, std::memory_order_relaxed);
  const bool first = test ? (g_mode & 2) != 0 : REXCVAR_GET(smwos_main_thread_first);
  static bool was = false;
  if (first != was && RexSwitchSetCurrentThreadPriorityOk(first ? 0x3A : 0x3B)) was = first;
#else
  (void)next;
#endif
}
}  // namespace

extern void smwos_webmon_frame(); void smwos_phases_frame() { smwos_webmon_frame();  // sub_828A8828's start: once a frame
  using Clock = std::chrono::steady_clock;
  static Clock::time_point start = Clock::now();
  static uint64_t tick0 = SmwosPhaseNow();
  static uint32_t frames = 0;
  ++frames;
  const auto now = Clock::now();
  const int test_s = REXCVAR_GET(smwos_ab_test_s);
  if (now - start < std::chrono::seconds(test_s > 0 ? test_s : REXCVAR_GET(smwos_phase_log_s))) return;
  const double ms = std::chrono::duration<double, std::milli>(now - start).count();
  const uint64_t tick1 = SmwosPhaseNow();
  const double per = ms / double(std::max<uint64_t>(tick1 - tick0, 1)) / frames;
  if (REXCVAR_GET(smwos_phase_log)) {
    std::vector<int> order;
    for (int i = 0; i < 160; ++i)
      if (g_smwos_phases[i].calls) order.push_back(i);
    std::sort(order.begin(), order.end(), [](int a, int b) { return g_smwos_phases[a].ticks > g_smwos_phases[b].ticks; });
    std::string s;
    char b[64];
    for (size_t k = 0; k < order.size() && k < 24; ++k) {
      const SmwosPhase& p = g_smwos_phases[order[k]];
      std::snprintf(b, sizeof(b), " %d:%08X %.2f", order[k], p.address, double(p.ticks) * per);
      s += b;
    }
    REXLOG_INFO("[smwos phases] mode {} | {} frames, {:.2f} ms each; ms a frame by call:{}", g_mode, frames, ms / frames, s);
  }
  for (SmwosPhase& p : g_smwos_phases) p.ticks = p.calls = 0;
  ApplyThreads(true);
  start = now;
  tick0 = tick1;
  frames = 0;
}
