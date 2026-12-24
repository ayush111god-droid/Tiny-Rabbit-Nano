#include <cstdio>
#include <cmath>
#include "d25_ubrl_b2.hpp"
using namespace tr::d25;

int main() {
  int pass = 0;
  ShilpaStripPlan sp = shilpa_plan_strips(1024u, 1024u, 3u, SHILPA_STRIP_BYTES);
  if (sp.strip_h == 170u && sp.strip_count == 7u && sp.strip_bytes <= SHILPA_STRIP_BYTES) ++pass;

  if (shilpa_psram_budget_ok(524288u, 153600u, 2000000u, ESP32_PSRAM_BYTES) &&
      !shilpa_psram_budget_ok(524288u, 153600u, 4000000u, ESP32_PSRAM_BYTES)) ++pass;

  KitbashScene8 sc;
  sc.add({1u, 10u, 0, 0, 0, 1000u}); sc.add({2u, 11u, 10, 5, 0, 500u});
  if (sc.count == 2u && sc.tri_budget_ok(500u, 1200u) && !sc.tri_budget_ok(700u, 1200u)) ++pass;

  u16 white = rgb888_to_rgb565(255u, 255u, 255u);
  u16 black = rgb888_to_rgb565(0u, 0u, 0u);
  if (white == 0xFFFFu && black == 0u && rgb565_luma(white) > 240u && rgb565_luma(black) == 0u) ++pass;

  if (ubrl_bitpack_bytes(100u, 2u) == 25u && ubrl_bitpack_bytes(10u, 3u) == 4u) ++pass;

  if (std::fabs(ubrl_weighted_fusion(0.8f, 0.6f, 1.0f, 0.5f, 0.25f, 0.25f) - 0.8f) < 1e-4f) ++pass;

  if (ubrl_adaptive_tier(3000000u, 300u) == TIER_ULTRA &&
      ubrl_adaptive_tier(1500000u, 100u) == TIER_NORMAL &&
      ubrl_adaptive_tier(500000u, 30u) == TIER_DRAFT) ++pass;

  u16 tx=0, ty=0;
  shilpa_tile_coords(5u, 4u, 64u, tx, ty);
  if (tx == 64u && ty == 64u) ++pass;

  const i32 pcm[4] = {30, -30, 30, -30};
  if (std::fabs(audio_rms_energy(pcm, 4u) - 30.f) < 1e-4f &&
      ubrl_sd_cluster_align(32769u) == 65536u) ++pass;

  if (ubrl_b_self_check()) ++pass;

  std::printf("Phase 074 (D25-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
