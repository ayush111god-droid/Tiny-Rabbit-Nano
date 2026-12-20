#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d11 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D11P41: 1-hop Knowledge-Graph RAG neighbor expansion
struct GraphEdge { u32 src=0, dst=0; u16 rel=0, w_q15=32767; };
inline u32 graph_expand_1hop(const GraphEdge* E, u32 nE, u32 node, u32* out, u32 cap) {
  u32 w=0;
  for (u32 i=0;i<nE && w<cap;++i) if (E[i].src==node) out[w++]=E[i].dst;
  return w;
}
// D11P42: Lost-in-the-Middle context reordering (best at start & end)
inline void lost_in_middle_order(const u32* ranked, u32 n, u32* out) {
  u32 lo=0, hi=n ? (n-1u) : 0u;
  for (u32 i=0;i<n;++i) {
    if ((i & 1u) == 0u) out[lo++] = ranked[i];
    else out[hi--] = ranked[i];
  }
}
// D11P43-P44: 4-subspace PQ LUT distance & Panini Anuvritti context carry
inline float pq_lut_dist_4(const float lut[4][16], const u8 code[4]) {
  return lut[0][code[0]&15u] + lut[1][code[1]&15u] + lut[2][code[2]&15u] + lut[3][code[3]&15u];
}
inline u32 panini_anuvritti_carry(u32 parent_tags, u32 child_tags, u32 override_mask=0u) {
  return (parent_tags & ~override_mask) | child_tags;
}
// D11P45-P46: Self-RAG 3-gate critique & CAG-vs-RAG router
struct SelfRagCritique {
  float rel=0.f, sup=0.f, use=0.f;
  bool accept(float t=0.6f) const { return rel>=t && sup>=t && use>=t; }
};
inline bool prefer_cag_over_rag(u32 corpus_toks, u32 cag_cap_toks) { return corpus_toks <= cag_cap_toks; }
// D11P47-P50: Sentence split finder, MinHash-4 dedup, telemetry & authority boost
inline u32 find_sentence_break(const char* s, u32 n, u32 target) {
  if (target >= n) return n;
  for (u32 i=target; i>0u; --i) {
    char c = s[i-1u];
    if (c=='.' || c=='!' || c=='?' || c=='\n') return i;
  }
  return target;
}
struct MinHash4 {
  u32 sig[4]={0xFFFFFFFFu,0xFFFFFFFFu,0xFFFFFFFFu,0xFFFFFFFFu};
  void update(u32 h) {
    static constexpr u32 M[4]={2654435761u,2246822519u,3266489917u,668265263u};
    for (int i=0;i<4;++i) { u32 v=(h^M[i])*M[(i+1)&3]; if (v<sig[i]) sig[i]=v; }
  }
  float sim(const MinHash4& o) const {
    u32 eq=0; for (int i=0;i<4;++i) if (sig[i]==o.sig[i]) ++eq;
    return float(eq) * 0.25f;
  }
};
struct RagHitTelemetry {
  u32 queries=0, cache_hits=0, parametric=0;
  u32 cache_hit_pm() const { return queries ? (cache_hits*1000u)/queries : 0u; }
};
inline float doc_authority_boost(float score, u8 tier) {
  static constexpr float B[4]={1.25f, 1.10f, 1.00f, 0.70f};
  return score * B[tier & 3u];
}
} // namespace tr::d11
