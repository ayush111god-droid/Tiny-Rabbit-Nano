#include <cstdio>
#include <cmath>
#include "d19_ctx_a2.hpp"
using namespace tr::d19;

int main() {
  int pass = 0;
  CtxBudget b{8192u, 512u, 512u, 1024u};
  if (ctx_available_for_history(b) == 6144u && ctx_utilization_pm(4096u, 8192u) == 500u &&
      ctx_needs_compaction(7000u, 8192u, 800u) && !ctx_needs_compaction(5000u, 8192u, 800u)) ++pass;

  if (streaming_keep_token(0u, 2000u, 4u, 128u) && streaming_keep_token(1999u, 2000u, 4u, 128u) &&
      !streaming_keep_token(500u, 2000u, 4u, 128u)) ++pass;

  if (rope_ntk_base(10000.f, 2.f, 64u) > 20000.f &&
      std::fabs(yarn_ramp_factor(1.f, 1.f, 32.f)) < 1e-4f &&
      std::fabs(yarn_ramp_factor(32.f, 1.f, 32.f) - 1.f) < 1e-4f) ++pass;

  if (h2o_heavy_hitter_keep(0.2f, 0.1f, false, false) &&
      !h2o_heavy_hitter_keep(0.05f, 0.1f, false, false) &&
      h2o_heavy_hitter_keep(0.01f, 0.1f, true, false)) ++pass;

  if (ctx_chunk_overlap_count(1000u, 400u, 100u) == 3u &&
      std::fabs(panini_sutra_compaction_ratio(1200u, 200u) - 6.f) < 1e-4f &&
      ctx_salience_score(0.5f, 0u, true) > ctx_salience_score(0.5f, 5u, false)) ++pass;

  CtxWindow8 w;
  w.push({1u, 100u, 1u, 0.9f, 1u, 1u});
  w.push({2u, 150u, 2u, 0.3f, 0u, 1u});
  w.push({3u, 200u, 3u, 0.7f, 0u, 1u});
  if (w.total_tokens() == 450u && w.evict_lowest_idx() == 1) ++pass;

  if (ctx_needle_attention_curve(0.0f) > ctx_needle_attention_curve(0.5f) &&
      ctx_needle_attention_curve(1.0f) > ctx_needle_attention_curve(0.5f)) ++pass;

  u64 kvb = ctx_kv_ram_bytes(1024u, 16u, 256u, 2u);
  if (kvb == 16777216ull && ctx_max_seq_for_ram(kvb, 16u, 256u, 2u) == 1024u) ++pass;

  if (ctx_turn_pin_eligible(true, false, 128u) && !ctx_turn_pin_eligible(false, false, 128u) &&
      std::fabs(ctx_kalachakra_age_weight(20u, 10u, 10.f) - 0.5f) < 1e-3f &&
      ctx_split_point_ok(256u, 128u, 512u)) ++pass;

  if (ctx_a_self_check()) ++pass;

  std::printf("Phase 055 (D19-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
