#include <cstdio>
#include <cmath>
#include "d18_rerank_b2.hpp"
using namespace tr::d18;

int main() {
  int pass = 0;
  if (std::fabs(pairwise_win_prob(1.f, 1.f) - 0.5f) < 1e-4f &&
      pairwise_win_prob(2.f, 0.f) > 0.85f) ++pass;

  u32 ids[4]={1u,2u,3u,4u}; float sc[4]={0.4f, 0.5f, 0.3f, 0.9f};
  sliding_window_rerank_step(ids, sc, 4u, 4u);
  if (ids[0] == 4u && std::fabs(sc[0] - 0.9f) < 1e-4f) ++pass;

  const u16 ia[3]={1u,3u,7u}, ib[2]={3u,7u}; const float va[3]={2.f,1.5f,4.f}, vb[2]={2.f,0.5f};
  if (std::fabs(splade_sparse_dot(ia, va, 3u, ib, vb, 2u) - 5.f) < 1e-4f) ++pass;

  if (simhash64_hamming(0b1010ull, 0b1100ull) == 2u && dedup_is_near_dup(0b1010ull, 0b1100ull, 3u) &&
      std::fabs(recency_rerank_decay(1.f, 60u, 60.f) - 0.5f) < 1e-3f) ++pass;

  if (std::fabs(query_term_coverage(0b1111u, 0b1010u) - 0.5f) < 1e-4f &&
      std::fabs(passage_density_score(4u, 10u) - 0.4f) < 1e-4f &&
      panini_anuvritti_ctx_boost(1.f, true) > 1.05f) ++pass;

  if (std::fabs(calibrated_rerank_fusion(0.8f, 0.6f, 1.f) - 0.77f) < 1e-4f) ++pass;

  RerankBudget rb{32u, 25u, 2500u};
  if (rb.admissible_count() == 10u && cascade_stage2_trigger(0.80f, 0.76f, 0.08f) &&
      !cascade_stage2_trigger(0.90f, 0.70f, 0.08f)) ++pass;

  const u16 toks[4]={100u, 200u, 150u, 100u}, srcs[3]={1u, 2u, 1u};
  if (token_budget_pack(toks, 4u, 460u) == 3u &&
      source_diversity_ok(srcs, 3u, 2u, 2u) && !source_diversity_ok(srcs, 3u, 1u, 2u)) ++pass;

  if (borda_count_score(1u, 2u, 10u) == 19u && score_margin_confidence(0.9f, 0.6f) > 0.29f &&
      abstention_retrieval_gate(0.2f, 0.35f) && !abstention_retrieval_gate(0.7f, 0.35f) &&
      citation_alignment_ok(0b110u, 0b111u) && rerank_b_digest(0x1234ull, 3u) != 0u) ++pass;

  if (rerank_b_self_check()) ++pass;

  std::printf("Phase 053 (D18-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
