#pragma once
#include <cstdint>
#include <cmath>
#include "d18_rerank_a1.hpp"
namespace tr::d18 {
// D18P11-P13: MMR diversity selector & Lost-in-the-Middle context reorder
inline float mmr_step_score(float rel, float max_sim, float lam=0.7f) {
  return lam * rel - (1.f - lam) * max_sim;
}
inline int mmr_pick_next(const float* rel, const float* max_sim, const u8* picked, u32 n, float lam=0.7f) {
  int best = -1; float best_sc = -1e9f;
  for (u32 i=0u; i<n; ++i) {
    if (picked[i]) continue;
    float s = mmr_step_score(rel[i], max_sim[i], lam);
    if (best < 0 || s > best_sc) { best_sc = s; best = int(i); }
  }
  return best;
}
inline void lost_in_middle_reorder(const u32* in_ids, u32* out_ids, u32 n) {
  u32 lo = 0u, hi = n ? (n - 1u) : 0u;
  for (u32 i=0u; i<n; ++i) {
    if ((i & 1u) == 0u) out_ids[lo++] = in_ids[i];
    else out_ids[hi--] = in_ids[i];
  }
}
// D18P14-P17: DCG@K, NDCG@K, MRR, Precision@K & Recall@K
inline float dcg_at_k(const float* gains, u32 n, u32 k) {
  u32 lim = k < n ? k : n; float s = 0.f;
  for (u32 i=0u; i<lim; ++i) s += gains[i] / (std::log(float(i + 2u)) / 0.69314718f);
  return s;
}
inline float ndcg_at_k(const float* gains, const float* ideal, u32 n, u32 k) {
  float idcg = dcg_at_k(ideal, n, k);
  return idcg > 1e-7f ? (dcg_at_k(gains, n, k) / idcg) : 0.f;
}
inline float mrr_score(u32 first_rel_rank) { return first_rel_rank ? (1.f / float(first_rel_rank)) : 0.f; }
inline float precision_at_k(u32 rel_topk, u32 k) { return k ? float(rel_topk) / float(k) : 0.f; }
inline float recall_at_k(u32 rel_topk, u32 total_rel) { return total_rel ? float(rel_topk) / float(total_rel) : 0.f; }
// D18P18-P20: Adaptive cutoff, "TRRR" header & D18-A self-check
inline u32 rerank_cutoff_idx(const RankedDoc* sorted, u32 n, float min_sc, u32 max_k) {
  u32 lim = max_k < n ? max_k : n, keep = 0u;
  while (keep < lim && sorted[keep].score >= min_sc) ++keep;
  return keep;
}
struct RerankHeaderA { u32 magic, ver, doc_count, checksum; };
inline RerankHeaderA make_rerank_header(u32 docs) {
  return RerankHeaderA{0x52525254u, 1u, docs, docs ^ 0xA5A55A5Au};
}
inline bool rerank_a_self_check() {
  RankedDoc d[2] = {{2u, 0.4f, 2u, 2u, 2u}, {1u, 0.9f, 1u, 1u, 0u}};
  rerank_sort_desc(d, 2u);
  u32 in[4]={10u,20u,30u,40u}, out[4]{}; lost_in_middle_reorder(in, out, 4u);
  return d[0].doc_id == 1u && out[0] == 10u && out[3] == 20u &&
         rrf_fuse_score(1u, 1u) > rrf_fuse_score(5u, 5u) &&
         make_rerank_header(2u).magic == 0x52525254u;
}
} // namespace tr::d18
