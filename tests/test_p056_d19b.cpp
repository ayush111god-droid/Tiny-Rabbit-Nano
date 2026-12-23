#include <cstdio>
#include <cmath>
#include "d19_ctx_b2.hpp"
using namespace tr::d19;

int main() {
  int pass = 0;
  PagedKvTable16 kv;
  int id = kv.alloc(0xAAu, 1u);
  if (id == 0 && kv.share(0u) && kv.blk[0].ref_cnt == 2u &&
      kv.release(0u) && kv.blk[0].ref_cnt == 1u && paged_blocks_needed(33u, 16u) == 3u) ++pass;

  if (kv_tier_promote_needed(2u, 4u, 3u) && !kv_tier_promote_needed(0u, 10u, 3u) &&
      kv_tier_evict_to_sd(1u, 5000u, 3000u) && !kv_tier_evict_to_sd(2u, 5000u, 3000u)) ++pass;

  u32 s0=0, l0=0, s2=0, l2=0;
  if (ring_attn_shard_range(10u, 0u, 3u, s0, l0) && s0 == 0u && l0 == 4u &&
      ring_attn_shard_range(10u, 2u, 3u, s2, l2) && s2 == 7u && l2 == 3u) ++pass;

  if (hierarchical_summary_levels(1600u, 200u, 2u) == 4u &&
      std::fabs(ctx_prefix_reuse_ratio(750u, 1000u) - 0.75f) < 1e-4f &&
      std::fabs(ctx_prefill_ms_est(500u, 1000.f) - 500.f) < 1e-3f) ++pass;

  if (ctx_anuvritti_carry_mask(0b1101u, 0b1011u, 0b0100u) == 0b1101u &&
      ctx_compaction_gain_bytes(4000u, 1000u, 64u) == 192000u) ++pass;

  CtxLedger8 led; led.record({1u, 0x111u, 2048u, 4u, 1u});
  u32 h1 = ctx_ledger_hash(led);
  led.record({2u, 0x222u, 3072u, 6u, 1u});
  if (h1 != ctx_ledger_hash(led) && led.count == 2u) ++pass;

  if (ctx_sliding_stride_ok(128u, 64u) && !ctx_sliding_stride_ok(128u, 0u) &&
      ctx_dynamic_budget_share(4000u, 250u) == 1000u &&
      ctx_overflow_truncate_len(800u, 512u) == 512u) ++pass;

  if (std::fabs(ctx_needle_recall_rate(9u, 10u) - 0.9f) < 1e-4f &&
      ctx_sd_swap_aligned_bytes(32769u) == 65536u) ++pass;

  if (ctx_pressure_level(400u) == 0u && ctx_pressure_level(700u) == 1u &&
      ctx_pressure_level(900u) == 2u && ctx_pressure_level(980u) == 3u &&
      ctx_b_digest(h1, 65536u) != 0u) ++pass;

  if (ctx_b_self_check()) ++pass;

  std::printf("Phase 056 (D19-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
