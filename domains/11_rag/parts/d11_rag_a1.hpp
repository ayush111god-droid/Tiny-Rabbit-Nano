#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d11 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D11P01-P02: 16B chunk metadata & sliding-window chunk planner
struct RagChunkMeta { u32 doc_id=0; u16 chunk_idx=0, byte_len=0; u32 byte_off=0, hash32=0; };
struct ChunkSpan { u32 off=0, len=0; };
inline u32 plan_chunk_count(u32 total, u32 sz, u32 ov) {
  if (!total || !sz) return 0u;
  if (total <= sz) return 1u;
  u32 step = (ov < sz) ? (sz - ov) : 1u;
  return 1u + (total - sz + step - 1u) / step;
}
inline ChunkSpan plan_chunk_bounds(u32 total, u32 sz, u32 ov, u32 idx) {
  u32 step = (ov < sz) ? (sz - ov) : 1u;
  u32 off = idx * step;
  if (off >= total) return {total, 0u};
  u32 rem = total - off;
  return {off, rem < sz ? rem : sz};
}
// D11P03-P05: Case-folded FNV-1a token hash & Okapi BM25 scoring
inline u32 fnv1a_token_hash(const char* s, u32 n) {
  u32 h=2166136261u;
  for (u32 i=0;i<n;++i) {
    u8 c=u8(s[i]); if (c>='A'&&c<='Z') c=u8(c+32u);
    h^=c; h*=16777619u;
  }
  return h;
}
inline float bm25_idf(u32 N, u32 df) {
  float num = float(N > df ? (N - df) : 0u) + 0.5f;
  return std::log(1.f + num / (float(df) + 0.5f));
}
inline float bm25_term_score(float tf, float dl, float avgdl, float idf, float k1=1.5f, float b=0.75f) {
  if (tf <= 0.f || avgdl <= 0.f) return 0.f;
  float denom = tf + k1 * (1.f - b + b * (dl / avgdl));
  return idf * (tf * (k1 + 1.f)) / (denom > 1e-6f ? denom : 1e-6f);
}
// D11P06-P09: Cosine sim, L2^2 dist, INT8 dot & L2 unit normalizer
inline float cosine_sim_f32(const float* a, const float* b, u32 d) {
  float dot=0.f, na=0.f, nb=0.f;
  for (u32 i=0;i<d;++i) { dot+=a[i]*b[i]; na+=a[i]*a[i]; nb+=b[i]*b[i]; }
  float den = std::sqrt(na * nb);
  return den > 1e-7f ? (dot / den) : 0.f;
}
inline float l2_dist_sq_f32(const float* a, const float* b, u32 d) {
  float s=0.f; for (u32 i=0;i<d;++i) { float df=a[i]-b[i]; s+=df*df; } return s;
}
inline int32_t dot_sim_i8(const int8_t* a, const int8_t* b, u32 d) {
  int32_t s=0; for (u32 i=0;i<d;++i) s += int32_t(a[i]) * int32_t(b[i]); return s;
}
inline void vec_l2_normalize(float* v, u32 d) {
  float n2=0.f; for (u32 i=0;i<d;++i) n2+=v[i]*v[i];
  float inv = n2 > 1e-12f ? (1.f / std::sqrt(n2)) : 0.f;
  for (u32 i=0;i<d;++i) v[i]*=inv;
}
// D11P10: Zero-heap 8-slot Top-K retrieval accumulator
struct TopKHeap8 {
  u32 ids[8]{}; float sc[8]{}; u8 cnt=0;
  void push(u32 id, float s) {
    if (cnt < 8u) { ids[cnt]=id; sc[cnt]=s; ++cnt; return; }
    u8 mi=0; for (u8 i=1;i<8u;++i) if (sc[i]<sc[mi]) mi=i;
    if (s > sc[mi]) { ids[mi]=id; sc[mi]=s; }
  }
  u32 best_id() const {
    if (!cnt) return 0u;
    u8 bi=0; for (u8 i=1;i<cnt;++i) if (sc[i]>sc[bi]) bi=i;
    return ids[bi];
  }
};
} // namespace tr::d11
