#pragma once
#include <cstdint>
#include "d18_rerank_b1.hpp"
namespace tr::d18 {
// D18P31-P33: Rerank latency budget, cascade stage-2 trigger & token budget packer
struct RerankBudget {
  u16 max_cand=32; u32 cap_ms=50, per_doc_us=2500;
  u16 admissible_count() const {
    u32 by_time = per_doc_us ? ((cap_ms * 1000u) / per_doc_us) : u32(max_cand);
    return u16(by_time < max_cand ? by_time : max_cand);
  }
};
inline bool cascade_stage2_trigger(float top1, float top2, float margin=0.08f) {
  return (top1 - top2) < margin;
}
inline u32 token_budget_pack(const u16* doc_toks, u32 n, u32 max_toks) {
  u32 used = 0u, kept = 0u;
  for (u32 i=0u; i<n; ++i) {
    if (used + doc_toks[i] > max_toks) break;
    used += doc_toks[i]; ++kept;
  }
  return kept;
}
// D18P34-P36: Source diversity cap, Borda aggregation & margin confidence
inline bool source_diversity_ok(const u16* src_ids, u32 n, u16 target_src, u8 max_per_src) {
  u8 cnt = 0u; for (u32 i=0u; i<n; ++i) if (src_ids[i] == target_src) ++cnt;
  return cnt < max_per_src;
}
inline u32 borda_count_score(u16 rank1, u16 rank2, u16 n_cand) {
  u32 s1 = (rank1 > 0u && rank1 <= n_cand) ? u32(n_cand - rank1 + 1u) : 0u;
  u32 s2 = (rank2 > 0u && rank2 <= n_cand) ? u32(n_cand - rank2 + 1u) : 0u;
  return s1 + s2;
}
inline float score_margin_confidence(float p1, float p2) {
  float d = p1 - p2; return d > 0.f ? d : 0.f;
}
// D18P37-P40: Abstention gate, citation alignment, digest & D18-B self-check
inline bool abstention_retrieval_gate(float best_ce_prob, float min_thresh=0.35f) {
  return best_ce_prob < min_thresh;
}
inline bool citation_alignment_ok(u32 claim_mask, u32 cited_doc_mask) {
  return claim_mask != 0u && ((claim_mask & cited_doc_mask) == claim_mask);
}
inline u32 rerank_b_digest(u64 sim_h, u32 kept) {
  return u32(sim_h ^ (sim_h >> 32)) ^ (kept * 2654435761u);
}
inline bool rerank_b_self_check() {
  const u16 ia[2]={1u,4u}, ib[2]={2u,4u}; const float va[2]={1.f,2.f}, vb[2]={3.f,2.5f};
  const u16 toks[3]={200u, 250u, 300u};
  RerankBudget rb{32u, 50u, 2500u};
  return std::fabs(splade_sparse_dot(ia, va, 2u, ib, vb, 2u) - 5.f) < 1e-4f &&
         dedup_is_near_dup(0xFF00ull, 0xFF03ull, 3u) && rb.admissible_count() == 20u &&
         token_budget_pack(toks, 3u, 500u) == 2u && citation_alignment_ok(0b101u, 0b111u);
}
} // namespace tr::d18
