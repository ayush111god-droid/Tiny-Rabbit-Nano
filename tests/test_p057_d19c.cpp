#include <cstdio>
#include <cmath>
#include "d19_ctx_c2.hpp"
using namespace tr::d19;

int main() {
  int pass = 0;
  VirtualCtxMap8 vm;
  vm.map_page(1u, 0u, 256u, true); vm.map_page(2u, 256u, 256u, false);
  if (vm.faults == 1u && vm.evict_clean_idx() == 0 && !vm.pg[0].resident) ++pass;

  if (std::fabs(ctx_kv_quant_savings_ratio(16u, 4u) - 4.f) < 1e-4f &&
      ctx_sparse_block_keep(0.35f, 0.2f) && !ctx_sparse_block_keep(0.1f, 0.2f)) ++pass;

  if (ctx_esp32_psram_fits(3145728u) && !ctx_esp32_psram_fits(3900000u)) ++pass;

  if (ctx_ghanapatha_summary_ok(0b1011u, 0b1111u) && !ctx_ghanapatha_summary_ok(0b1011u, 0b1001u)) ++pass;

  if (std::fabs(ctx_tps_drop_pct(100.f, 75.f) - 25.f) < 1e-3f &&
      ctx_auto_offload_needed(4000000u, 3000000u)) ++pass;

  if (std::fabs(ctx_goal_anchor_score(0b1111u, 0b1110u) - 0.75f) < 1e-4f &&
      ctx_emergency_trim_target(900u, 1000u) == 250u &&
      ctx_rope_pos_remap(512u, 128u) == 384u) ++pass;

  CtxHealthReport ok{700u, 1u, 0u, 0.92f, 0.90f}, bad{980u, 3u, 2u, 0.70f, 0.60f};
  if (ctx_health_ok(ok) && !ctx_health_ok(bad)) ++pass;

  if (ctx_darwin_godel_tune_window(4000u, 0.75f, 8192u) == 5000u &&
      ctx_darwin_godel_tune_window(4000u, 0.92f, 8192u) == 4000u) ++pass;

  if (ctx_cross_plane_promote(3u, false) && !ctx_cross_plane_promote(1u, false) &&
      ctx_deterministic_seed(5u, 8u) != ctx_deterministic_seed(6u, 8u) &&
      ctx_commit_safe(true, true, true) && !ctx_commit_safe(false, true, true)) ++pass;

  if (domain19_full_lock()) ++pass;

  std::printf("Phase 057 (D19-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
