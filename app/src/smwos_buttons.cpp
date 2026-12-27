// smwos-nx (2026-12-27, the user: "ZL and ZR are tiny"): the panels of ZL and ZR, drawn wider (smwos_buttons.h draws their
// picture for it). The generated functions call in at two places (tools/smwos_buttons_inserts.py):
//   sub_825E82A8  an icon within a text, about to be drawn: r3 the panel's model, r4 its matrix, r5 how (+16 the scale)
//   sub_825C04F0  a button on its own (fights, screens): r3 it, +340 which one (6 ZL, 7 ZR), r4 the panel's model, r7 its
//                 own matrix
// A model's +32 is its middle (the bounding sphere's): the panel's x starts at its left edge, so it is moved back too.
#include "smwos_buttons.h"

#include <bit>
#include <cstdint>
#include <cstring>

#include <rex/hook.h>

REX_EXTERN(__imp__sub_825B9A90);  // draws a panel: the matrix at r7 times the one at r6

namespace {

float Load(const uint8_t* p) {
  uint32_t v;
  std::memcpy(&v, p, 4);
  return std::bit_cast<float>(__builtin_bswap32(v));
}

void Store(uint8_t* p, float f) {
  const uint32_t v = __builtin_bswap32(std::bit_cast<uint32_t>(f));
  std::memcpy(p, &v, 4);
}

// The matrix with x stretched around the model's middle; scale: what the game multiplies x by before the matrix.
void Widen(uint8_t* matrix, const uint8_t* model, float scale) {
  const float back = (smwos::buttons::kWiden - 1) * Load(model + 32) * scale;
  for (int i = 0; i < 3; ++i) {
    const float x = Load(matrix + i * 4);
    Store(matrix + i * 4, x * smwos::buttons::kWiden);
    Store(matrix + 48 + i * 4, Load(matrix + 48 + i * 4) - back * x);
  }
}

}  // namespace

void smwos_buttons_text(PPCContext& ctx, uint8_t* base, uint32_t character) {
  if (character == '&' || character == '!') Widen(base + ctx.r4.u32, base + ctx.r3.u32, Load(base + ctx.r5.u32 + 16));
}

void smwos_buttons_draw_wide(PPCContext& ctx, uint8_t* base) {
  const uint32_t r1 = ctx.r1.u32, copy = (r1 - 80) & ~15u;
  std::memcpy(base + copy, base + (ctx.r7.u32 & ~15u), 64);
  Widen(base + copy, base + ctx.r4.u32, 1);
  ctx.r7.u64 = copy;
  ctx.r1.u64 = copy - 16;
  __imp__sub_825B9A90(ctx, base);
  ctx.r1.u64 = r1;
}
