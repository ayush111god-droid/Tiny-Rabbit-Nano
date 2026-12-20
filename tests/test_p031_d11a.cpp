#include <cstdio>
#include <cmath>
#include "d11_rag_a2.hpp"
using namespace tr::d11;

int main() {
  int pass = 0;
  auto sp = plan_chunk_bounds(100u, 40u, 10u, 2u);
  if (sizeof(RagChunkMeta) == 16u && plan_chunk_count(100u, 40u, 10u) == 3u &&
      sp.off == 60u && sp.len == 40u) ++pass;

  if (fnv1a_token_hash("Veda", 4u) == fnv1a_token_hash("veda", 4u) &&
      fnv1a_token_hash("Veda", 4u) != fnv1a_token_hash("Sutra", 5u)) ++pass;

  float idf = bm25_idf(100u, 5u);
  float s1 = bm25_term_score(2.f, 50.f, 50.f, idf);
  float s2 = bm25_term_score(1.f, 50.f, 50.f, idf);
  if (idf > 2.f && s1 > s2 && s2 > 0.f) ++pass;

  float v[2]={3.f, 4.f}; vec_l2_normalize(v, 2u);
  const float u[2]={0.6f, 0.8f};
  const int8_t ia[2]={2, -3}, ib[2]={4, -5};
  if (std::fabs(cosine_sim_f32(v, u, 2u) - 1.f) < 1e-4f &&
      l2_dist_sq_f32(v, u, 2u) < 1e-6f && dot_sim_i8(ia, ib, 2u) == 23) ++pass;

  TopKHeap8 tk; for (u32 i=1;i<=10;++i) tk.push(i, float(i) * 0.5f);
  if (tk.cnt == 8u && tk.best_id() == 10u) ++pass;

  if (rrf_score(1u) > rrf_score(5u) &&
      std::fabs(hybrid_fuse_score(0.8f, 0.2f, 0.5f) - 0.5f) < 1e-4f &&
      mmr_score(0.9f, 0.1f, 0.7f) > mmr_score(0.9f, 0.9f, 0.7f)) ++pass;

  BloomFilter64 bf; u32 h1 = fnv1a_token_hash("nyaya", 5u); bf.add(h1);
  ChunkDedupSet16 dd;
  if (bf.maybe_contains(h1) && dd.insert_unique(h1) && !dd.insert_unique(h1) && dd.cnt == 1u) ++pass;

  ContextBudgetPack cb{512, 0, 0};
  if (cb.try_add(300) && !cb.try_add(300) && cb.remaining() == 212u && cb.chunks == 1u) ++pass;

  if (sizeof(CitationSpan) == 8u && sizeof(RagIndexHdr) == 16u &&
      std::fabs(mask_jaccard_u32(0b1110u, 0b0111u) - 0.5f) < 1e-4f) ++pass;

  if (rag_a_self_check()) ++pass;

  std::printf("Phase 031 (D11-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
