#pragma once
#include <cstdint>
#include "c06_madhava_series.hpp"
namespace tr::refinery {
// Chamber 07 (P0901-P1050): Sulba-Sutra Geometry & Shilpa-Kitbash Strip Renderer
// P0901-P0940: Baudhayana Sulba-Sutra sqrt(2) = 577/408 & Pythagorean triple verifier
inline double sulba_sqrt2() { return 577.0 / 408.0; } // 1 + 1/3 + 1/(3*4) - 1/(3*4*34)
inline bool sulba_is_right_triple(u32 a, u32 b, u32 c) {
  return a > 0u && b > 0u && c > 0u && (u64(a)*a + u64(b)*b == u64(c)*c);
}
// P0941-P0980: Shilpa-Sastra Talamana proportional scaling & RGB565 pack
inline u16 talamana_scale(u16 base_px, u8 num_tala, u8 den_tala) {
  if (den_tala == 0u) return 0u;
  return u16((u32(base_px) * u32(num_tala)) / u32(den_tala));
}
inline u16 pack_rgb565(u8 r, u8 g, u8 b) {
  return u16((u16(r >> 3) << 11) | (u16(g >> 2) << 5) | u16(b >> 3));
}
// P0981-P1020: SHILPA-KITBASH ESP32-CAM 512KB strip buffer, 4MB PSRAM & 32KB FAT32 align
constexpr u32 KITBASH_STRIP_MAX = 524288u;  // 512 KB
constexpr u32 ESP32_PSRAM_MAX   = 4194304u; // 4 MB
constexpr u32 FAT32_CLUSTER_32K = 32768u;
inline bool kitbash_strip_fits_512kb(u16 w, u16 strip_h, u8 bpp) {
  return w > 0u && strip_h > 0u && bpp > 0u &&
         (u64(w) * u64(strip_h) * u64(bpp) <= u64(KITBASH_STRIP_MAX));
}
inline bool kitbash_psram_fits_4mb(u32 bytes) { return bytes <= ESP32_PSRAM_MAX; }
inline u32 fat32_align_32kb(u32 bytes) {
  return ((bytes + FAT32_CLUSTER_32K - 1u) / FAT32_CLUSTER_32K) * FAT32_CLUSTER_32K;
}
// P1021-P1050: Chamber 07 self-check
inline bool chamber07_self_check() {
  return ref_abs(sulba_sqrt2() - 1.41421356) < 3e-6 &&
         sulba_is_right_triple(3u, 4u, 5u) && sulba_is_right_triple(15u, 36u, 39u) &&
         talamana_scale(108u, 10u, 9u) == 120u &&
         kitbash_strip_fits_512kb(640u, 128u, 2u) &&
         !kitbash_strip_fits_512kb(1024u, 512u, 2u) &&
         fat32_align_32kb(32769u) == 65536u;
}
} // namespace tr::refinery
