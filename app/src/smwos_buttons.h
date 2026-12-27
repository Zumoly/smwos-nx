// smwos-nx (2026-12-26, the user: "redesign ZL and ZR as per switchlauncher icon style, ZR blue background and ZL red, the
// same sizes as original RT and LT, swap A for B, X for Y wherever they're displayed"). The game draws every button prompt,
// those inside texts too, from 256x256 BC3 sheets of GAME.XEPACK: one X Y / A B (128x128 cells), one LT | RT (each fills
// 3..124 x 39..216 of its 128x256 half). No other pack has them. Both are changed as they are uploaded, in every level;
// guest memory stays the game's. Host block order (little-endian). Plain functions: tex36/btest.cpp on the PC shows them.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace smwos::buttons {

// A level of the X Y / A B sheet: its left and right halves change places, so X <-> Y and A <-> B.
inline void SwapFaces(uint8_t* dst, uint32_t pitch, uint32_t width) {
  const uint32_t half = width / 8;  // blocks
  for (uint32_t row = 0; half && row < width / 4; ++row)
    std::swap_ranges(dst + size_t(row) * pitch, dst + size_t(row) * pitch + half * 16, dst + size_t(row) * pitch + half * 16);
}

// The sheet's 16th row of blocks (1024 bytes, FNV-1a), different from every other texture's.
inline bool IsFaceSheet(const uint8_t* row15) {
  uint64_t h = 0xcbf29ce484222325ull;
  for (int i = 0; i < 1024; ++i) h = (h ^ row15[i]) * 0x100000001b3ull;
  return h == 0xda19d799a865dcf3ull;
}

struct Texel { float r, g, b, a; };

// Whether (x, y) of a 40 x 62 letter box is ink.
inline bool Ink(int letter, float x, float y) {
  constexpr float W = 40, H = 62, T = 13;
  if (x < 0 || y < 0 || x > W || y > H) return false;
  if (letter == 'Z') {
    if (y < T || y > H - T) return true;
    const float right = W - (y - T) * (W - 17) / (H - 2 * T);  // the slanted stroke, 17 wide
    return x <= right && x >= right - 17;
  }
  if (letter == 'L') return x < T + 1 || y > H - T;
  // R: a stem, a bowl, a leg
  constexpr float B = 36;  // the bowl's height
  if (x < T + 1) return true;
  if (y <= B) {
    const auto round = [](float px, float py, float left, float top, float right, float bottom) {
      const float r = (bottom - top) / 2, cx = right - r;
      if (px < left || py < top || py > bottom) return false;
      return px <= cx || (px - cx) * (px - cx) + (py - top - r) * (py - top - r) <= r * r;
    };
    return round(x, y, 0, 0, W - 1, B) && !round(x, y, T, T - 1, W - T - 1, B - T + 1);
  }
  const float left = 15 + (y - B) * 10 / (H - B);
  return x >= left && x <= left + 15.5f;
}

// How much wider than the game does ZL and ZR are drawn (tools/smwos_buttons_inserts.py). 2026-12-27, the user: "ZL and ZR
// are tiny, do the same upscaling done in the voice reader homebrew": there the pill lies on its side, 1.45 times as wide as
// high. The game's own panels are half as wide as high; LT's and RT's extent below, 122 x 178, times this is 1.45.
constexpr float kWiden = 1.45f * 178 / 122;

// The sheet at (u, v), in texels of its 256x256 level: SwitchLauncher's button (drawButtonFace: a pill, lighter to the top,
// darker to the bottom, over a dark one a little lower), white letters. Squeezed here, right again once drawn wider.
inline Texel Sample(float u, float v) {
  const bool right = u >= 128;
  constexpr float X0 = 3, X1 = 125, Y0 = 39, Y1 = 217, kDrop = 9;  // LT's and RT's own extent
  constexpr float W = (X1 - X0) * kWiden;                          // as drawn, in the texels of v
  const float x = ((right ? u - 128 : u) - X0) * kWiden;
  const auto pill = [&](float top, float bottom) {
    const float r = (bottom - top) / 2, cx = std::clamp(x, r, W - r), cy = (top + bottom) / 2;
    return (x - cx) * (x - cx) + (v - cy) * (v - cy) <= r * r;
  };
  const float face[3] = {right ? 44.f : 177.f, right ? 98.f : 45.f, right ? 190.f : 52.f};  // its X blue, its B red
  if (!pill(Y0, Y1 - kDrop)) {
    if (!pill(Y0 + kDrop, Y1)) return {0, 0, 0, 0};
    const float ink[3] = {13, 16, 23};
    return {face[0] * .28f + ink[0] * .72f, face[1] * .28f + ink[1] * .72f, face[2] * .28f + ink[2] * .72f, 1};
  }
  const float height = Y1 - kDrop - Y0, t = (v - Y0) / height * 2 - 1;  // -1 the top, 1 the bottom
  constexpr float kLetter = 1.6f;                                      // 64 x 99 each, 14 apart
  const float ly = (v - (Y0 + height / 2)) / kLetter + 31, lx = (x - W / 2) / kLetter + 44.5f;
  if (Ink('Z', lx, ly) || Ink(right ? 'R' : 'L', lx - 49, ly)) return {255, 255, 255, 1};
  const float to = t < 0 ? 255.f : 0.f, k = t < 0 ? -t * .42f : t * .36f;
  return {face[0] + (to - face[0]) * k, face[1] + (to - face[1]) * k, face[2] + (to - face[2]) * k, 1};
}

// A level of the LT | RT sheet, drawn anew as BC3.
inline void EncodeTriggers(uint8_t* dst, uint32_t pitch, uint32_t width) {
  const uint32_t blocks = (width + 3) / 4;
  const float step = 256.f / float(width) / 4;  // 4 x 4 samples a texel
  for (uint32_t by = 0; by < blocks; ++by)
    for (uint32_t bx = 0; bx < blocks; ++bx) {
      Texel t[16];
      for (int i = 0; i < 16; ++i) {
        Texel s{};
        for (int j = 0; j < 16; ++j) {
          const Texel p = Sample((float((bx * 4 + i % 4) * 4 + j % 4) + .5f) * step, (float((by * 4 + i / 4) * 4 + j / 4) + .5f) * step);
          s.r += p.r * p.a, s.g += p.g * p.a, s.b += p.b * p.a, s.a += p.a;
        }
        if (s.a > 0) s.r /= s.a, s.g /= s.a, s.b /= s.a;
        s.a /= 16;
        t[i] = s;
      }
      // The two colours furthest apart are the ends.
      const auto distance = [](const Texel& a, const Texel& b) {
        return (a.r - b.r) * (a.r - b.r) + (a.g - b.g) * (a.g - b.g) + (a.b - b.b) * (a.b - b.b);
      };
      int e0 = -1, e1 = -1;
      float widest = -1;
      for (int i = 0; i < 16; ++i)
        for (int j = i; j < 16; ++j)
          if (t[i].a > 0 && t[j].a > 0 && distance(t[i], t[j]) > widest) widest = distance(t[i], t[j]), e0 = i, e1 = j;
      const auto pack = [](const Texel& c) {
        return uint32_t(c.r * 31 / 255 + .5f) << 11 | uint32_t(c.g * 63 / 255 + .5f) << 5 | uint32_t(c.b * 31 / 255 + .5f);
      };
      uint32_t c0 = e0 < 0 ? 0 : pack(t[e0]), c1 = e0 < 0 ? 0 : pack(t[e1]);
      if (c0 < c1) std::swap(c0, c1);
      const auto unpack = [](uint32_t c) {
        return Texel{float(c >> 11) * 255 / 31, float(c >> 5 & 63) * 255 / 63, float(c & 31) * 255 / 31, 1};
      };
      Texel ramp[4] = {unpack(c0), unpack(c1)};
      for (int k = 0; k < 2; ++k) {
        const float w = k ? 2.f / 3 : 1.f / 3;
        ramp[2 + k] = {ramp[0].r + (ramp[1].r - ramp[0].r) * w, ramp[0].g + (ramp[1].g - ramp[0].g) * w,
                       ramp[0].b + (ramp[1].b - ramp[0].b) * w, 1};
      }
      uint64_t alpha = 255;  // ends 255 and 0, six steps between
      uint32_t color = 0;
      for (int i = 0; i < 16; ++i) {
        const int a = int(t[i].a * 7 + .5f);
        alpha |= uint64_t(a == 7 ? 0 : a == 0 ? 1 : 8 - a) << (16 + 3 * i);
        int best = 0;
        for (int k = 1; k < 4; ++k)
          if (t[i].a > 0 && distance(t[i], ramp[k]) < distance(t[i], ramp[best])) best = k;
        color |= uint32_t(best) << (2 * i);
      }
      uint8_t* out = dst + size_t(by) * pitch + bx * 16;
      const uint16_t ends[2] = {uint16_t(c0), uint16_t(c1)};
      std::memcpy(out, &alpha, 8);
      std::memcpy(out + 8, ends, 4);
      std::memcpy(out + 12, &color, 4);
    }
}

// The same, drawn once: the game uploads the sheets again and again while it loads. One caller at a time (the renderer's
// texture lock).
inline void DrawTriggers(uint8_t* dst, uint32_t pitch, uint32_t width) {
  static std::vector<uint8_t> kept[9];
  int level = 0;
  while (level < 8 && (256u >> level) > width) ++level;
  const uint32_t blocks = (width + 3) / 4, row = blocks * 16;
  std::vector<uint8_t>& sheet = kept[level];
  if (sheet.empty()) {
    sheet.resize(size_t(row) * blocks);
    EncodeTriggers(sheet.data(), row, width);
  }
  for (uint32_t y = 0; y < blocks; ++y) std::memcpy(dst + size_t(y) * pitch, sheet.data() + size_t(y) * row, row);
}

}  // namespace smwos::buttons
