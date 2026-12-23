#pragma once
#include <cstdint>
#include <cmath>
#include "d18_rerank_a2.hpp"
#include "d18_rerank_b2.hpp"
namespace tr::d18 {
// D18P41-P43: 8-slot rerank cache, query specificity & adaptive hybrid alpha
struct RerankCacheSlot { u32 q_hash=0, top_doc=0, hits=0; float top_sc=0.f; u8 valid=0; };
struct RerankCache8 {
  RerankCacheSlot s[8]{};
  void put(u32 qh, u32 doc, float sc) {
    int vic = 0; u32 min_h = 0xFFFFFFFFu;
    for (int i=0; i<8; ++i) {
      if (!s[i].valid || s[i].q_hash == qh) { s[i]={qh,doc,1u,sc,1u}; return; }
      if (s[i].hits < min_h) { min_h = s[i].hits; vic = i; }
    }
    s[vic] = {qh, doc, 1u, sc, 1u};
  }
  u32 lookup(u32 qh) {
    for (int i=0; i<8; ++i) if (s[i].valid && s[i].q_hash == qh) { ++s[i].hits; return s[i].top_doc; }
    return 0u;
  }
};
inline float query_specificity_ratio(float max_idf, float mean_idf) {
  return mean_idf > 1e-4f ? (max_idf / mean_idf) : 1.f;
}
inline float adaptive_hybrid_alpha(float q_spec) {
  float a = 0.25f + 0.15f * (q_spec - 1.f);
  return a < 0.15f ? 0.15f : (a > 0.70f ? 0.70f : a);
}
// D18P44-P47: Listwise softmax-4, KL divergence, Kendall tau-4 & MAP-4
inline void listwise_softmax_top4(const float logits[4], float probs[4], float temp=1.f) {
  float t = temp > 1e-4f ? temp : 1e-4f, mx = logits[0];
  for (int i=1; i<4; ++i) if (logits[i] > mx) mx = logits[i];
  float sum = 0.f;
  for (int i=0; i<4; ++i) { probs[i] = std::exp((logits[i] - mx) / t); sum += probs[i]; }
  for (int i=0; i<4; ++i) probs[i] /= (sum > 1e-7f ? sum : 1.f);
}
inline float kl_divergence_4(const float p[4], const float q[4]) {
  float kl = 0.f;
  for (int i=0; i<4; ++i) if (p[i] > 1e-7f && q[i] > 1e-7f) kl += p[i] * std::log(p[i] / q[i]);
  return kl;
}
inline float kendall_tau_4(const u32 a[4], const u32 b[4]) {
  int conc = 0, disc = 0;
  for (int i=0; i<4; ++i) for (int j=i+1; j<4; ++j) {
    int pa = (a[i] < a[j]) ? 1 : -1, pb = (b[i] < b[j]) ? 1 : -1;
    if (pa == pb) ++conc; else ++disc;
  }
  return float(conc - disc) / 6.f;
}
inline float map_score_4(const u8 rel[4]) {
  u32 hits = 0u; float sum_p = 0.f;
  for (u32 i=0u; i<4u; ++i) if (rel[i]) { ++hits; sum_p += float(hits) / float(i + 1u); }
  return hits ? (sum_p / float(hits)) : 0.f;
}
// D18P48-P50: u8 score quant, ESP32 fast gate & Ghanapatha order-bias check
inline u8 rerank_quantize_score_u8(float prob) {
  if (prob <= 0.f) return 0u;
  if (prob >= 1.f) return 255u;
  return u8(prob * 255.f + 0.5f);
}
inline bool rerank_esp32_fast_gate(u16 cand_count, u32 ram_bytes) {
  return cand_count <= 16u && ram_bytes <= 8192u;
}
inline bool ghanapatha_rank_stable(u32 fwd_top_id, u32 rev_top_id) {
  return fwd_top_id != 0u && fwd_top_id == rev_top_id;
}
} // namespace tr::d18
