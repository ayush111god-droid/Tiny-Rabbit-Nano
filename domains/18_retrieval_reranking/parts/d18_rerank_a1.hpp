#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d18 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D18P01-P03: RankedDoc, Reciprocal Rank Fusion & convex hybrid fusion
struct RankedDoc { u32 doc_id=0; float score=0.f; u16 rank_lex=0, rank_vec=0; u8 source_tier=2; };
inline float rrf_fuse_score(u16 rank_a, u16 rank_b, float k=60.f) {
  float sa = rank_a ? (1.f / (k + float(rank_a))) : 0.f;
  float sb = rank_b ? (1.f / (k + float(rank_b))) : 0.f;
  return sa + sb;
}
inline float convex_score_fuse(float lex_norm, float vec_norm, float alpha=0.35f) {
  return alpha * lex_norm + (1.f - alpha) * vec_norm;
}
// D18P04-P06: Min-max norm, z-score norm & temperature-scaled cross-encoder sigmoid
inline void minmax_normalize(float* sc, u32 n) {
  if (!n) return;
  float lo = sc[0], hi = sc[0];
  for (u32 i=1u; i<n; ++i) { if (sc[i] < lo) lo = sc[i]; if (sc[i] > hi) hi = sc[i]; }
  float span = hi - lo;
  for (u32 i=0u; i<n; ++i) sc[i] = span > 1e-7f ? (sc[i] - lo) / span : 0.f;
}
inline void zscore_normalize(float* sc, u32 n) {
  if (!n) return;
  float mean = 0.f; for (u32 i=0u; i<n; ++i) mean += sc[i];
  mean /= float(n);
  float var = 0.f; for (u32 i=0u; i<n; ++i) { float d = sc[i] - mean; var += d * d; }
  float sd = std::sqrt(var / float(n));
  for (u32 i=0u; i<n; ++i) sc[i] = sd > 1e-7f ? (sc[i] - mean) / sd : 0.f;
}
inline float cross_encoder_sigmoid(float logit, float temp=1.f) {
  float t = temp > 1e-4f ? temp : 1e-4f;
  return 1.f / (1.f + std::exp(-logit / t));
}
// D18P07-P10: ColBERT MaxSim, BM25+, Pramana tier boost & deterministic sort
inline float colbert_maxsim(const float* q, u8 nq, const float* d, u8 nd, u8 dim) {
  float total = 0.f;
  for (u8 i=0u; i<nq; ++i) {
    float best = -1e9f;
    for (u8 j=0u; j<nd; ++j) {
      float dot = 0.f;
      for (u8 k=0u; k<dim; ++k) dot += q[i*dim + k] * d[j*dim + k];
      if (dot > best) best = dot;
    }
    total += (nd ? best : 0.f);
  }
  return total;
}
inline float bm25_plus_term(u32 tf, u32 dl, float avgdl, float idf, float k1=1.2f, float b=0.75f, float delta=1.f) {
  float norm = 1.f - b + b * (float(dl) / (avgdl > 1e-3f ? avgdl : 1.f));
  float f = float(tf);
  return idf * (((f * (k1 + 1.f)) / (f + k1 * norm)) + delta);
}
inline float pramana_rerank_boost(float base_sc, u8 tier) {
  const float mult[4] = {1.15f, 1.08f, 1.00f, 0.85f};
  return base_sc * mult[tier < 4u ? tier : 3u];
}
inline void rerank_sort_desc(RankedDoc* docs, u32 n) {
  for (u32 i=1u; i<n; ++i) {
    RankedDoc key = docs[i]; u32 j = i;
    while (j > 0u && (docs[j-1u].score < key.score ||
          (docs[j-1u].score == key.score && docs[j-1u].doc_id > key.doc_id))) {
      docs[j] = docs[j-1u]; --j;
    }
    docs[j] = key;
  }
}
} // namespace tr::d18
