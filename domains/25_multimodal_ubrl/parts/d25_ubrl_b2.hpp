#pragma once
#include <cstdint>
#include <cmath>
#include "d25_ubrl_b1.hpp"
namespace tr::d25 {
// D25P31-P34: Weighted multimodal fusion, adaptive tier & tile coordinates
inline float ubrl_weighted_fusion(float st, float sa, float sv, float wt, float wa, float wv) {
  float ws = wt + wa + wv;
  return ws > 1e-6f ? ((st * wt + sa * wa + sv * wv) / ws) : 0.f;
}
inline u8 ubrl_adaptive_tier(u32 free_psram_b, u32 latency_ms) {
  if (free_psram_b >= 2097152u && latency_ms >= 250u) return TIER_ULTRA;
  if (free_psram_b >= 1048576u && latency_ms >= 80u) return TIER_NORMAL;
  return TIER_DRAFT;
}
inline void shilpa_tile_coords(u16 idx, u16 tiles_x, u16 tile_sz, u16& ox, u16& oy) {
  if (tiles_x == 0u) { ox = oy = 0u; return; }
  ox = u16((idx % tiles_x) * tile_sz);
  oy = u16((idx / tiles_x) * tile_sz);
}
// D25P35-P38: VC-02 audio RMS energy & 32 KB FAT32 microSD cluster alignment
inline float audio_rms_energy(const i32* pcm, u8 n) {
  if (n == 0u) return 0.f;
  double acc = 0.0;
  for (u8 i = 0u; i < n; ++i) acc += double(pcm[i]) * double(pcm[i]);
  return float(std::sqrt(acc / double(n)));
}
inline u32 ubrl_sd_cluster_align(u32 bytes) {
  constexpr u32 C = 32768u;
  return bytes == 0u ? C : ((bytes + C - 1u) & ~(C - 1u));
}
// D25P39-P40: D25-B self-check
inline bool ubrl_b_self_check() {
  ShilpaStripPlan sp = shilpa_plan_strips(1024u, 1024u, 3u, SHILPA_STRIP_BYTES);
  return sp.strip_bytes <= SHILPA_STRIP_BYTES && sp.strip_count > 1u &&
         shilpa_psram_budget_ok(SHILPA_STRIP_BYTES, 153600u, 2097152u, ESP32_PSRAM_BYTES) &&
         ubrl_sd_cluster_align(40000u) == 65536u;
}
} // namespace tr::d25
