// smwos-nx (2026-12-23, fps in big fights): Web of Shadows' three hottest mixing loops as native NEON. The console's
// stack profile (Test B, 12-16 fps fights): the audio thread 32 ms a frame against 7 in light play, 15 of them here.
//   sub_82A68778  biquad filter (a sample at a time; the translation kept f0-f13 in the context, a store and a load each)
//   sub_82A63050  mix: dst += src * gain, constant or ramped, 16 floats a turn
//   sub_82A6C428  16.16 linear resampler, 4 outputs a turn (8 lvlx and 2 table shuffles became 4 loads)
// Same operations in the same order and rounding (REX_VMADDFP's: fused on the console), so the same samples. Called
// from the generated functions (tools/smwos_audio_inserts.py), which keep their own loops for what is declined here.
#pragma once
#if defined(__SWITCH__) && defined(__aarch64__) && !defined(SMWOS_AUDIO_NATIVE_OFF)
#define SMWOS_AUDIO_NATIVE 1
#include <arm_neon.h>
#include <cstdint>
#include <cstring>

namespace smwos_audio {

[[gnu::always_inline]] static inline float LoadBE(const uint8_t* p) {
  return vget_lane_f32(vreinterpret_f32_u8(vrev32_u8(vreinterpret_u8_u32(vld1_dup_u32(reinterpret_cast<const uint32_t*>(p))))), 0);
}
[[gnu::always_inline]] static inline void StoreBE(uint8_t* p, float v) {
  vst1_lane_u32(reinterpret_cast<uint32_t*>(p), vreinterpret_u32_u8(vrev32_u8(vreinterpret_u8_f32(vdup_n_f32(v)))), 0);
}
[[gnu::always_inline]] static inline float32x4_t Load4(const uint8_t* p) {
  return vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(p)));
}
[[gnu::always_inline]] static inline void Store4(uint8_t* p, float32x4_t v) {
  vst1q_u8(p, vrev32q_u8(vreinterpretq_u8_f32(v)));
}

// f0 / f11 the last two inputs, f13 / f10 the last two outputs; c the four coefficients.
struct Biquad { float f0, f11, f13, f10; };
[[gnu::noinline]] static void BiquadRun(uint8_t* s, uint32_t n, const uint8_t* coef, Biquad& b) {
  const float c0 = LoadBE(coef), c1 = LoadBE(coef + 4), c2 = LoadBE(coef + 8), c3 = LoadBE(coef + 12);
  float f0 = b.f0, f11 = b.f11, f13 = b.f13, f10 = b.f10;
  do {
    const float x = LoadBE(s);
    const float f2 = __builtin_fmaf(f10, c3, __builtin_fmaf(x + f11, c0, c1 * f0));
    f11 = f0;
    f0 = x;
    f10 = f13;
    f13 = __builtin_fmaf(c2, f13, f2);
    StoreBE(s, f13);
    s += 4;
  } while (--n);
  b = {f0, f11, f13, f10};
}

// A context vector (guest element 0 in lane 3) with guest element 0 in lane 0.
[[gnu::always_inline]] static inline float32x4_t Gain(const float* v) {
  const float32x4_t r = vrev64q_f32(vld1q_f32(v));
  return vextq_f32(r, r, 2);
}
template <bool kRamp>
[[gnu::noinline]] static void MixRun(uint8_t* d, const uint8_t* s, uint32_t turns, float32x4_t g0, float32x4_t g1,
                                     float32x4_t g2, float32x4_t g3, float32x4_t inc) {
  do {
    const float32x4_t a0 = vfmaq_f32(Load4(d), Load4(s), g0), a1 = vfmaq_f32(Load4(d + 16), Load4(s + 16), g1);
    const float32x4_t a2 = vfmaq_f32(Load4(d + 32), Load4(s + 32), g2), a3 = vfmaq_f32(Load4(d + 48), Load4(s + 48), g3);
    if constexpr (kRamp) {
      g0 = vaddq_f32(g0, inc);
      g1 = vaddq_f32(g1, inc);
      g2 = vaddq_f32(g2, inc);
      g3 = vaddq_f32(g3, inc);
    }
    Store4(d, a0);
    Store4(d + 16, a1);
    Store4(d + 32, a2);
    Store4(d + 48, a3);
    s += 64;
    d += 64;
  } while (--turns);
}
// The turns the original makes (at least one): the source past its end by whole turns.
[[gnu::always_inline]] static inline uint32_t MixTurns(uint32_t src, uint32_t end) {
  return end > src + 64 ? (end - src + 63) / 64 : 1;
}
[[gnu::always_inline]] static inline bool MixOk(uint32_t src, uint32_t dst, uint32_t turns) {
  return !((src | dst) & 15u) && uint64_t(src) + uint64_t(turns) * 64 <= 0xFFFFFFFFull &&
         uint64_t(dst) + uint64_t(turns) * 64 <= 0xFFFFFFFFull;
}

[[gnu::noinline]] static void ResampleRun(uint8_t* o, const uint8_t* src, uint32_t pos, uint32_t step, uint32_t turns) {
  if (step == 0x10000u && !(pos & 0xFFFFu)) {  // no resampling: (x1 - x0) * 0 + x0 is x0
    const uint8_t* s = src + size_t(pos >> 16) * 2;
    do {
      const int16x4_t v = vreinterpret_s16_u8(vrev16_u8(vld1_u8(s)));
      Store4(o, vcvtq_n_f32_s32(vmovl_s16(v), 15));
      s += 8;
      o += 16;
    } while (--turns);
    return;
  }
  const uint32_t first[4] = {pos, pos + step, pos + 2 * step, pos + 3 * step};
  uint32x4_t p = vld1q_u32(first);
  const uint32x4_t inc = vdupq_n_u32(step * 4), mask = vdupq_n_u32(0xFFFFu);
  do {
    const uint32_t p1 = pos + step, p2 = p1 + step, p3 = p2 + step;
    uint32x4_t w = vdupq_n_u32(0);  // each lane a sample and the one after it
    w = vld1q_lane_u32(reinterpret_cast<const uint32_t*>(src + size_t(pos >> 16) * 2), w, 0);
    w = vld1q_lane_u32(reinterpret_cast<const uint32_t*>(src + size_t(p1 >> 16) * 2), w, 1);
    w = vld1q_lane_u32(reinterpret_cast<const uint32_t*>(src + size_t(p2 >> 16) * 2), w, 2);
    w = vld1q_lane_u32(reinterpret_cast<const uint32_t*>(src + size_t(p3 >> 16) * 2), w, 3);
    pos = p3 + step;
    const int32x4_t be = vreinterpretq_s32_u8(vrev32q_u8(vreinterpretq_u8_u32(w)));  // x0 high, x1 low
    const float32x4_t x0 = vcvtq_n_f32_s32(vshrq_n_s32(be, 16), 15);
    const float32x4_t x1 = vcvtq_n_f32_s32(vshrq_n_s32(vshlq_n_s32(be, 16), 16), 15);
    const float32x4_t f = vcvtq_n_f32_u32(vandq_u32(p, mask), 16);
    Store4(o, vfmaq_f32(x0, vsubq_f32(x1, x0), f));
    p = vaddq_u32(p, inc);
    o += 16;
  } while (--turns);
}

}  // namespace smwos_audio

// Uses at the insertion points: 'base', REX_CARD and the function's registers are the generated function's.
#define SMWOS_AUDIO_CARDS(ea, len)                                                         \
  do {                                                                                     \
    for (uint32_t c_ = (ea) >> 12, e_ = uint32_t((ea) + (len) - 1) >> 12; c_ <= e_; ++c_)  \
      REX_CARD(c_ << 12);                                                                  \
  } while (0)
#endif
