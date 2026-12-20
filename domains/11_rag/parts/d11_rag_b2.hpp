#pragma once
#include <cstdint>
#include <cmath>
#include "d11_rag_b1.hpp"
namespace tr::d11 {
// D11P31-P32: Cross-encoder rerank blend & Navya-Nyaya Pramana trust weight
inline float rerank_blend(float stage1_score, float ce_logit, float w_ce=0.65f) {
  float ce = 1.f / (1.f + std::exp(-ce_logit));
  return w_ce * ce + (1.f - w_ce) * stage1_score;
}
enum class PramanaKind : u8 { PRATYAKSHA=0, ANUMANA=1, SHABDA=2, UNVERIFIED=3 };
inline float pramana_weight(PramanaKind k) {
  static constexpr float W[4]={1.0f, 0.85f, 0.75f, 0.35f};
  return W[u8(k) & 3u];
}
// D11P33-P35: Contradiction flag, grounding coverage & microSD shard router
inline bool contradiction_flag(float sim, int8_t pol_a, int8_t pol_b) {
  return sim >= 0.7f && (int(pol_a) * int(pol_b) < 0);
}
inline float ground_coverage(u32 supported_claims, u32 total_claims) {
  if (!total_claims) return 1.f;
  float r = float(supported_claims) / float(total_claims);
  return r > 1.f ? 1.f : r;
}
inline u32 rag_shard_for_doc(u32 doc_id, u32 num_shards) {
  if (!num_shards) return 0u;
  u32 h = (doc_id * 2654435761u) ^ (doc_id >> 16u);
  return h % num_shards;
}
// D11P36-P39: Tombstone mask, multi-hop sub-query plan, overlap & latency guard
struct TombstoneMask64 {
  u64 del=0;
  void mark_deleted(u8 idx) { if (idx<64u) del |= (1ull<<idx); }
  bool is_live(u8 idx) const { return idx<64u && !(del & (1ull<<idx)); }
  u32 live_count(u32 total) const {
    u32 n = total<64u ? total : 64u, c=0;
    for (u32 i=0;i<n;++i) if (!(del & (1ull<<i))) ++c;
    return c;
  }
};
struct SubQueryPlan4 {
  u32 hashes[4]{}; u8 cnt=0, done_mask=0;
  bool add(u32 h) { if (cnt>=4u) return false; hashes[cnt++]=h; return true; }
  void mark_done(u8 i) { if (i<cnt) done_mask |= u8(1u<<i); }
  bool all_done() const { return cnt>0u && done_mask == u8((1u<<cnt)-1u); }
};
inline float token_overlap_ratio(const u32* q, u32 qn, const u32* c, u32 cn) {
  if (!qn || !cn) return 0.f;
  u32 hits=0;
  for (u32 i=0;i<qn;++i) {
    for (u32 j=0;j<cn;++j) if (q[i]==c[j]) { ++hits; break; }
  }
  return float(hits) / float(qn);
}
inline bool rag_can_rerank(u32 budget_ms, u32 spent_ms, u32 rerank_cost_ms=15u) {
  return budget_ms >= spent_ms + rerank_cost_ms;
}
// D11P40: Domain 11-B self-check
inline bool rag_b_self_check() {
  const float a[4]={1.f, -1.f, 0.5f, 2.f};
  SemanticCache8 sc; sc.put(a, 77u);
  TombstoneMask64 tm; tm.mark_deleted(1u);
  return hamming_dist_64(simhash_64(a, 4u), simhash_64(a, 4u)) == 0u &&
         sc.find_hit(a) == 77 && !tm.is_live(1u) && pramana_weight(PramanaKind::PRATYAKSHA) == 1.f;
}
} // namespace tr::d11
