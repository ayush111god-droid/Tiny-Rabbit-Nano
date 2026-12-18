#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d06_kv_b1.hpp"
namespace tr::d06 {
// D06P28-P31: Cosine sim, KV merge, RoPE shift angle & 2D rotation
inline float kv_cosine_sim(const float* a, const float* b, u32 d) {
  float dot=0.f, na=0.f, nb=0.f; for (u32 i=0;i<d;++i) { dot+=a[i]*b[i]; na+=a[i]*a[i]; nb+=b[i]*b[i]; }
  float den=std::sqrt(na*nb); return den>1e-7f ? dot/den : 0.f;
}
inline void kv_merge_weighted(float* dst, const float* src, u32 d, float wd, float ws) {
  float inv=(wd+ws)>1e-7f ? 1.f/(wd+ws) : .5f; for (u32 i=0;i<d;++i) dst[i]=(dst[i]*wd+src[i]*ws)*inv;
}
inline float kv_rope_shift_angle(int dp, u32 pi, u32 hd, float base=10000.f) {
  return float(dp) * std::pow(base, -2.f * float(pi) / float(hd?hd:2u));
}
inline void kv_apply_rope_shift2(float& k0, float& k1, float th) {
  float c=std::cos(th), s=std::sin(th), n0=k0*c-k1*s, n1=k0*s+k1*c; k0=n0; k1=n1;
}
// D06P32-P34: Prefetch ring, attention entropy & PyramidKV budget
struct KvPrefetchReq { u16 layer, blk; };
struct KvPrefetchQueue8 {
  KvPrefetchReq q[8]{}; u8 head=0, tail=0, count=0;
  bool push(u16 l, u16 b) { if (count>=8u) return false; q[tail++&7u]={l,b}; ++count; return true; }
  bool pop(KvPrefetchReq& o) { if (!count) return false; o=q[head++&7u]; --count; return true; }
};
inline float kv_attn_entropy(const float* w, u32 n) {
  float h=0.f; for (u32 i=0;i<n;++i) if (w[i]>1e-7f) h-=w[i]*std::log(w[i]); return h;
}
inline u32 kv_pyramid_budget(u32 l, u32 nl, u32 mx, u32 mn) {
  return (nl<=1u||mx<=mn) ? mx : (mx - u32((float(l)/float(nl-1u))*float(mx-mn)));
}
// D06P35-P39: Hit stats, eviction count, dirty mask, TTFT & hdr check
struct KvHitStats { u32 hits=0, misses=0; void record(bool h) { if (h) ++hits; else ++misses; } float hit_rate() const { u32 t=hits+misses; return t?float(hits)/float(t):0.f; } };
inline u32 kv_evict_needed(u32 c, u32 inc, u32 mx) { return (c+inc>mx)?(c+inc-mx):0u; }
struct KvDirtyMask32 { u32 m=0; void mark(u32 b) { if (b<32u) m|=(1u<<b); } void clear(u32 b) { if (b<32u) m&=~(1u<<b); } bool dirty(u32 b) const { return b<32u&&(m&(1u<<b)); } };
inline float kv_ttft_saved_ms(u32 toks, float ms) { return float(toks)*ms; }
inline bool kv_validate_offload_hdr(const KvOffloadHeader& h, u16 crc) { return h.magic==0x54524B56u && h.tier<=2u && h.crc16==crc; }
// D06P40: D06-B self-check
inline bool kv_b_self_check() {
  float a=1.f, b=0.f, th=kv_rope_shift_angle(3,0,8); kv_apply_rope_shift2(a,b,th); kv_apply_rope_shift2(a,b,-th);
  return std::fabs(a-1.f)<1e-5f && std::fabs(b)<1e-5f && kv_cla_donor_layer(5,2)==4u;
}
} // namespace tr::d06
