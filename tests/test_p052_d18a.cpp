#include <cstdio>
#include <cmath>
#include "d18_rerank_a2.hpp"
using namespace tr::d18;

int main() {
  int pass = 0;
  if (rrf_fuse_score(1u, 2u) > rrf_fuse_score(5u, 6u) &&
      std::fabs(convex_score_fuse(1.f, 0.5f, 0.4f) - 0.7f) < 1e-4f) ++pass;

  float mm[3] = {2.f, 4.f, 6.f}; minmax_normalize(mm, 3u);
  float zs[3] = {2.f, 4.f, 6.f}; zscore_normalize(zs, 3u);
  if (std::fabs(mm[0]) < 1e-4f && std::fabs(mm[1] - 0.5f) < 1e-4f && std::fabs(mm[2] - 1.f) < 1e-4f &&
      std::fabs(zs[1]) < 1e-4f && zs[2] > 1.f) ++pass;

  if (std::fabs(cross_encoder_sigmoid(0.f) - 0.5f) < 1e-4f &&
      cross_encoder_sigmoid(2.f, 1.f) > 0.85f) ++pass;

  const float q[4]={1.f,0.f, 0.f,1.f}, d[4]={1.f,0.f, 0.5f,0.5f};
  if (std::fabs(colbert_maxsim(q, 2u, d, 2u, 2u) - 1.5f) < 1e-4f &&
      bm25_plus_term(2u, 100u, 100.f, 1.5f) > bm25_plus_term(1u, 100u, 100.f, 1.5f)) ++pass;

  RankedDoc arr[3] = {{3u, 0.5f, 3u, 3u, 2u}, {1u, 0.9f, 1u, 1u, 0u}, {2u, 0.9f, 2u, 1u, 1u}};
  rerank_sort_desc(arr, 3u);
  if (arr[0].doc_id == 1u && arr[1].doc_id == 2u && arr[2].doc_id == 3u &&
      pramana_rerank_boost(1.f, 0u) > pramana_rerank_boost(1.f, 3u)) ++pass;

  const float rel[3]={0.9f, 0.85f, 0.7f}, msim[3]={0.95f, 0.1f, 0.2f};
  const u8 pk[3]={0u, 0u, 0u};
  if (mmr_pick_next(rel, msim, pk, 3u, 0.7f) == 1) ++pass;

  const u32 in[5]={1u,2u,3u,4u,5u}; u32 out[5]{};
  lost_in_middle_reorder(in, out, 5u);
  if (out[0] == 1u && out[4] == 2u && out[1] == 3u && out[3] == 4u && out[2] == 5u) ++pass;

  const float g[3]={3.f, 2.f, 1.f}, ideal[3]={3.f, 2.f, 1.f};
  if (std::fabs(ndcg_at_k(g, ideal, 3u, 3u) - 1.f) < 1e-4f &&
      std::fabs(mrr_score(2u) - 0.5f) < 1e-4f) ++pass;

  if (std::fabs(precision_at_k(3u, 5u) - 0.6f) < 1e-4f &&
      std::fabs(recall_at_k(3u, 6u) - 0.5f) < 1e-4f &&
      rerank_cutoff_idx(arr, 3u, 0.8f, 3u) == 2u) ++pass;

  if (rerank_a_self_check()) ++pass;

  std::printf("Phase 052 (D18-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
