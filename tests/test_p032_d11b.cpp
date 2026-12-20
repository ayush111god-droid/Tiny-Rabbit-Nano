#include <cstdio>
#include <cmath>
#include "d11_rag_b2.hpp"
using namespace tr::d11;

int main() {
  int pass = 0;
  const float v1[4]={1.f, -1.f, 2.f, -3.f}, v2[4]={1.f, 1.f, 2.f, -3.f};
  if (hamming_dist_64(simhash_64(v1, 4u), simhash_64(v2, 4u)) == 1u) ++pass;

  int8_t q8[4]{}; float sc = quantize_embed_i8(v1, q8, 4u);
  if (sc > 0.f && q8[3] == -127 && hnsw_level_from_u32(1u) <= 6u) ++pass;

  const float C[4]={0.f, 0.f, 10.f, 10.f}, q[2]={9.f, 11.f};
  if (ivf_nearest_centroid(q, C, 2u, 2u) == 1u) ++pass;

  InvertedPostings8 ip; ip.add(42u, 3u); ip.add(99u, 1u);
  if (ip.lookup_tf(42u) == 3u && ip.lookup_tf(7u) == 0u && sizeof(ParentChildLink) == 12u) ++pass;

  SemanticCache8 cache; const float q4[4]={1.f,0.f,0.f,0.f}, q_near[4]={0.99f,0.1f,0.f,0.f};
  cache.put(q4, 55u);
  if (cache.find_hit(q_near, 0.95f) == 55 && recency_decay_weight(10.f) < 1.f &&
      route_rag_query(true, 5u, 0.5f) == QueryRoute::SPARSE_ONLY &&
      route_rag_query(false, 12u, 0.8f) == QueryRoute::HYBRID_RERANK) ++pass;

  if (rerank_blend(0.5f, 4.f) > rerank_blend(0.5f, -4.f) &&
      pramana_weight(PramanaKind::PRATYAKSHA) > pramana_weight(PramanaKind::UNVERIFIED)) ++pass;

  if (contradiction_flag(0.85f, 1, -1) && !contradiction_flag(0.85f, 1, 1) &&
      std::fabs(ground_coverage(3u, 4u) - 0.75f) < 1e-4f && rag_shard_for_doc(123u, 8u) < 8u) ++pass;

  TombstoneMask64 tm; tm.mark_deleted(0u); tm.mark_deleted(3u);
  SubQueryPlan4 sq; sq.add(11u); sq.add(22u); sq.mark_done(0u); sq.mark_done(1u);
  if (tm.live_count(5u) == 3u && !tm.is_live(3u) && sq.all_done()) ++pass;

  const u32 qh[2]={10u, 20u}, ch[3]={20u, 30u, 40u};
  if (std::fabs(token_overlap_ratio(qh, 2u, ch, 3u) - 0.5f) < 1e-4f &&
      rag_can_rerank(50u, 30u, 15u) && !rag_can_rerank(50u, 40u, 15u)) ++pass;

  if (rag_b_self_check()) ++pass;

  std::printf("Phase 032 (D11-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
