// smwos-nx (2026-12-25, fps in big fights): the time of each call in the game's own frame function (sub_828A8828, a flat
// list of its subsystems) and in its caller, put there by tools/smwos_phases_inserts.py. smwos_phases.cpp logs them.
#pragma once
#include <cstdint>
#if defined(_WIN32)
#include <intrin.h>
#endif
struct SmwosPhase { uint64_t ticks; uint32_t calls, address; };
extern SmwosPhase g_smwos_phases[160];
static inline uint64_t SmwosPhaseNow() {
#if defined(__aarch64__)
  uint64_t v; __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v)); return v;
#else
  return __rdtsc();
#endif
}
// Only the game's main thread runs these functions: no atomics.
struct SmwosPhaseScope {
  uint32_t i; uint64_t t;
  SmwosPhaseScope(uint32_t index, uint32_t address) : i(index), t(SmwosPhaseNow()) { g_smwos_phases[index].address = address; }
  ~SmwosPhaseScope() { g_smwos_phases[i].ticks += SmwosPhaseNow() - t; ++g_smwos_phases[i].calls; }
};
#define SMWOS_PHASE(index, address) SmwosPhaseScope smwos_phase_((index), (address))
