#pragma once
#include <cstdint>
#include <cmath>
#include "d11_rag_c1.hpp"
namespace tr::d11 {
// D11P51: Extractive passage compression keep-ratio
inline float passage_keep_ratio(u32 need_toks, u32 avail_toks) {
  if (avail_toks >= need_toks) return 1.0f;
  return (avail_toks * 2u >= need_toks) ? 0.7f : 0.45f;
}
// D11P52: ColBERT-style late-interaction MaxSim scorer
inline float colbert_maxsim(const float* Q, u32 nQ, const float* D, u32 nD, u32 dim) {
  float total=0.f;
  for (u32 q=0;q<nQ;++q) {
    float best=-1e30f;
    for (u32 d=0;d<nD;++d) {
      float dot=0.f; for (u32 i=0;i<dim;++i) dot += Q[q*dim+i] * D[d*dim+i];
      if (dot > best) best = dot;
    }
    if (nD) total += best;
  }
  return total;
}
// D11P53-P55: Metadata pre-filter, compaction trigger & prompt-injection guard
struct RagFilterPred {
  u32 domain_mask=0xFFFFFFFFu; u16 min_year=0;
  bool matches(u8 domain_bit, u16 year) const {
    return ((domain_mask & (1u << (domain_bit & 31u))) != 0u) && year >= min_year;
  }
};
inline bool rag_needs_compaction(u32 tombstones, u32 total_chunks) {
  return total_chunks > 0u && (tombstones * 100u) / total_chunks >= 25u;
}
inline bool chunk_safe_for_prompt(const u8* s, u32 n) {
  for (u32 i=0;i<n;++i) if (s[i] < 0x09u || s[i] == 0x7Fu) return false;
  return true;
}
// D11P56-P59: Recall@K, MRR, "TRRS" snapshot header & FNV-1a digest
inline float rag_recall_at_k(const u32* ret, u32 k, const u32* gold, u32 ng) {
  if (!ng) return 1.f;
  u32 hits=0;
  for (u32 g=0;g<ng;++g) for (u32 i=0;i<k;++i) if (ret[i]==gold[g]) { ++hits; break; }
  return float(hits) / float(ng);
}
inline float rag_mrr(const u32* ret, u32 k, u32 gold_id) {
  for (u32 i=0;i<k;++i) if (ret[i]==gold_id) return 1.f / float(i + 1u);
  return 0.f;
}
struct RagSnapshotHdr {
  u32 magic=0x53525254u; u16 ver=1, shards=1; u32 docs=0, crc=0;
  bool valid() const { return magic==0x53525254u && ver>=1u && shards>0u; }
};
inline u32 rag_fnv_checksum(const u8* d, u32 n) {
  u32 h=2166136261u; for (u32 i=0;i<n;++i) { h^=d[i]; h*=16777619u; } return h;
}
// D11P60: Domain 11 full lock self-test
inline bool domain11_full_lock() {
  const u32 rk[4]={10,20,30,40}; u32 ord[4]{}; lost_in_middle_order(rk, 4u, ord);
  const float Q[2]={1.f,0.f}, D[4]={0.f,1.f, 1.f,0.f};
  SelfRagCritique sr{0.9f, 0.8f, 0.85f}; RagSnapshotHdr hdr; hdr.docs=50u;
  return ord[0]==10u && ord[3]==20u && std::fabs(colbert_maxsim(Q,1u,D,2u,2u)-1.f)<1e-4f &&
         sr.accept() && hdr.valid() && panini_anuvritti_carry(0b101u, 0b010u)==0b111u;
}
} // namespace tr::d11
