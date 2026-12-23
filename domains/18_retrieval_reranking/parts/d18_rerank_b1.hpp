#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d18 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D18P21-P23: Pairwise Bradley-Terry prob, RankGPT sliding window & SPLADE sparse dot
inline float pairwise_win_prob(float sa, float sb) { return 1.f / (1.f + std::exp(-(sa - sb))); }
inline void sliding_window_rerank_step(u32* ids, float* sc, u32 n, u32 win) {
  if (n < 2u || win < 2u) return;
  u32 lim = win < n ? win : n;
  for (u32 i=n; i>1u; --i) {
    u32 idx = i - 1u;
    if (n - idx > lim) break;
    if (sc[idx] > sc[idx - 1u]) {
      float ts = sc[idx]; sc[idx] = sc[idx-1u]; sc[idx-1u] = ts;
      u32 ti = ids[idx]; ids[idx] = ids[idx-1u]; ids[idx-1u] = ti;
    }
  }
}
inline float splade_sparse_dot(const u16* ia, const float* va, u8 na, const u16* ib, const float* vb, u8 nb) {
  u8 a=0u, b=0u; float s = 0.f;
  while (a < na && b < nb) {
    if (ia[a] == ib[b]) { s += va[a] * vb[b]; ++a; ++b; }
    else if (ia[a] < ib[b]) ++a;
    else ++b;
  }
  return s;
}
// D18P24-P26: SimHash64 Hamming dedup & recency decay
inline u8 simhash64_hamming(u64 a, u64 b) {
  u64 x = a ^ b; u8 c = 0u; while (x) { x &= (x - 1ull); ++c; } return c;
}
inline bool dedup_is_near_dup(u64 h1, u64 h2, u8 max_dist=3u) { return simhash64_hamming(h1, h2) <= max_dist; }
inline float recency_rerank_decay(float sc, u32 age_days, float half_life=60.f) {
  return sc * std::exp(-0.69314718f * float(age_days) / (half_life > 1.f ? half_life : 1.f));
}
// D18P27-P30: Query coverage, passage density, Anuvritti boost & 3-signal fusion
inline u8 rerank_pop32(u32 x) { u8 c=0u; while (x) { x &= (x - 1u); ++c; } return c; }
inline float query_term_coverage(u32 q_mask, u32 d_mask) {
  u8 qn = rerank_pop32(q_mask); return qn ? float(rerank_pop32(q_mask & d_mask)) / float(qn) : 0.f;
}
inline float passage_density_score(u16 hit_terms, u16 span_toks) {
  return span_toks ? float(hit_terms) / float(span_toks) : 0.f;
}
inline float panini_anuvritti_ctx_boost(float sc, bool carries_parent) { return carries_parent ? (sc * 1.07f) : sc; }
inline float calibrated_rerank_fusion(float ce_prob, float rrf_norm, float cov) {
  return 0.55f * ce_prob + 0.30f * rrf_norm + 0.15f * cov;
}
} // namespace tr::d18
