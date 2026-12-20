#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d11 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D11P21-P22: 64-bit binary SimHash & portable Hamming distance
inline u64 simhash_64(const float* v, u32 d) {
  u64 h=0; u32 n = d < 64u ? d : 64u;
  for (u32 i=0;i<n;++i) if (v[i] >= 0.f) h |= (1ull << i);
  return h;
}
inline u32 hamming_dist_64(u64 a, u64 b) {
  u64 x = a ^ b; u32 c = 0;
  while (x) { x &= (x - 1ull); ++c; }
  return c;
}
// D11P23-P25: Symmetric INT8 embed quantizer, HNSW level & IVF nearest centroid
inline float quantize_embed_i8(const float* in, int8_t* out, u32 d) {
  float mx=0.f; for (u32 i=0;i<d;++i) { float a=std::fabs(in[i]); if (a>mx) mx=a; }
  float sc = mx > 1e-7f ? (mx / 127.f) : 1.f, inv = 1.f / sc;
  for (u32 i=0;i<d;++i) {
    int q = int(std::round(in[i] * inv));
    out[i] = int8_t(q > 127 ? 127 : (q < -127 ? -127 : q));
  }
  return sc;
}
inline u8 hnsw_level_from_u32(u32 r, float mL=0.36f, u8 max_lvl=6u) {
  float u = (float(r & 0xFFFFu) + 1.f) / 65537.f;
  int lvl = int(-std::log(u) * mL);
  return lvl <= 0 ? 0u : (lvl > int(max_lvl) ? max_lvl : u8(lvl));
}
inline u32 ivf_nearest_centroid(const float* q, const float* C, u32 K, u32 d) {
  u32 best=0; float bdist=1e30f;
  for (u32 k=0;k<K;++k) {
    float s=0.f; for (u32 i=0;i<d;++i) { float df=q[i]-C[k*d+i]; s+=df*df; }
    if (s < bdist) { bdist=s; best=k; }
  }
  return best;
}
// D11P26-P28: Inverted postings, parent-child chunk link & 8-slot semantic cache
struct InvertedPostings8 {
  u32 doc[8]{}; u16 tf[8]{}; u8 cnt=0;
  bool add(u32 d, u16 f) { if (cnt>=8u) return false; doc[cnt]=d; tf[cnt]=f; ++cnt; return true; }
  u16 lookup_tf(u32 d) const { for (u8 i=0;i<cnt;++i) if (doc[i]==d) return tf[i]; return 0u; }
};
struct ParentChildLink { u32 parent_id=0, child_id=0; u16 child_off=0, pad=0; };
struct SemanticCache8 {
  float vec[8][4]{}; u32 ans_id[8]{}; u8 ok[8]{}, nxt=0;
  void put(const float* q4, u32 id) {
    u8 s=nxt++&7u; for (int i=0;i<4;++i) vec[s][i]=q4[i]; ans_id[s]=id; ok[s]=1u;
  }
  int find_hit(const float* q4, float thresh=0.92f) const {
    for (int s=0;s<8;++s) if (ok[s]) {
      float dot=0.f, na=0.f, nb=0.f;
      for (int i=0;i<4;++i) { dot+=q4[i]*vec[s][i]; na+=q4[i]*q4[i]; nb+=vec[s][i]*vec[s][i]; }
      float den = std::sqrt(na*nb);
      if (den>1e-7f && (dot/den)>=thresh) return int(ans_id[s]);
    }
    return -1;
  }
};
// D11P29-P30: KALACHAKRA recency decay & adaptive RAG query router
inline float recency_decay_weight(float age_days, float lambda=0.05f) {
  return age_days <= 0.f ? 1.f : std::exp(-lambda * age_days);
}
enum class QueryRoute : u8 { SKIP_RAG=0, SPARSE_ONLY=1, DENSE_ONLY=2, HYBRID_RERANK=3 };
inline QueryRoute route_rag_query(bool has_exact_id, u16 q_toks, float entropy) {
  if (q_toks <= 2u && !has_exact_id && entropy < 0.2f) return QueryRoute::SKIP_RAG;
  if (has_exact_id) return QueryRoute::SPARSE_ONLY;
  return entropy >= 0.6f ? QueryRoute::HYBRID_RERANK : QueryRoute::DENSE_ONLY;
}
} // namespace tr::d11
