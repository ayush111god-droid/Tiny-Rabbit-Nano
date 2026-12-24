#pragma once
#include <cstdint>
#include "d25_ubrl_a2.hpp"
namespace tr::d25 {
// D25P21-P24: SHILPA-KITBASH 512 KB strip planner & 4 MB PSRAM guard
constexpr u32 SHILPA_STRIP_BYTES = 524288u;
constexpr u32 ESP32_PSRAM_BYTES = 4194304u;
struct ShilpaStripPlan { u16 img_w=0, img_h=0, strip_h=0, strip_count=0; u32 strip_bytes=0; };
inline ShilpaStripPlan shilpa_plan_strips(u16 w, u16 h, u8 bpp, u32 max_strip_b) {
  ShilpaStripPlan p{w, h, 0u, 0u, 0u};
  u32 row_b = u32(w) * u32(bpp);
  if (row_b == 0u || h == 0u || max_strip_b < row_b) return p;
  u32 rows = max_strip_b / row_b;
  if (rows > h) rows = h;
  p.strip_h = u16(rows);
  p.strip_count = u16((u32(h) + rows - 1u) / rows);
  p.strip_bytes = rows * row_b;
  return p;
}
inline bool shilpa_psram_budget_ok(u32 strip_b, u32 fb_b, u32 model_b, u32 max_psram) {
  return u64(strip_b) + u64(fb_b) + u64(model_b) <= u64(max_psram);
}
// D25P25-P27: 8-part procedural kitbash scene
struct KitbashPart { u16 part_id=0, mat_id=0; i32 x=0, y=0, z=0; u16 scale_pm=1000u; };
struct KitbashScene8 {
  KitbashPart parts[8]{}; u8 count=0;
  bool add(const KitbashPart& k) { if (count >= 8u || k.part_id == 0u) return false; parts[count++] = k; return true; }
  bool tri_budget_ok(u32 tris_per_part, u32 max_tris) const { return u64(count) * u64(tris_per_part) <= u64(max_tris); }
};
// D25P28-P30: RGB565 packing, luma & bit-packed payload sizing
inline u16 rgb888_to_rgb565(u8 r, u8 g, u8 b) {
  return u16(((u16(r >> 3) << 11) | (u16(g >> 2) << 5) | u16(b >> 3)));
}
inline u8 rgb565_luma(u16 c) {
  u32 r = ((c >> 11) & 31u) * 8u, g = ((c >> 5) & 63u) * 4u, b = (c & 31u) * 8u;
  return u8((r * 77u + g * 150u + b * 29u) >> 8);
}
inline u32 ubrl_bitpack_bytes(u32 elems, u8 bits_per_elem) {
  return u32((u64(elems) * u64(bits_per_elem) + 7ull) >> 3);
}
} // namespace tr::d25
