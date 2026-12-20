#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d12 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D12P21: 16-node zero-heap RadixAttention shared prefix tree
struct RadixNode { u32 tok_h=0; int8_t parent=-1; u8 used=0; u16 refs=0; };
struct RadixPrefixTree16 {
  RadixNode n[16]{};
  int insert(int8_t par, u32 tok_h) {
    for (int i=0;i<16;++i) if (n[i].used && n[i].parent==par && n[i].tok_h==tok_h) { ++n[i].refs; return i; }
    for (int i=0;i<16;++i) if (!n[i].used) { n[i]={tok_h,par,1u,1u}; return i; }
    return -1;
  }
  int find(int8_t par, u32 tok_h) const {
    for (int i=0;i<16;++i) if (n[i].used && n[i].parent==par && n[i].tok_h==tok_h) return i;
    return -1;
  }
  void release(int idx) { if (idx>=0&&idx<16&&n[idx].used&&n[idx].refs) --n[idx].refs; }
};
// D12P22-P23: RoPE position delta & in-place pair re-phasing for cache stitching
inline int32_t cag_stitch_rope_delta(u32 new_pos, u32 cached_pos) { return int32_t(new_pos) - int32_t(cached_pos); }
inline void cag_rope_rephase_pair(float& k0, float& k1, float dtheta) {
  float c=std::cos(dtheta), s=std::sin(dtheta), a=k0, b=k1;
  k0 = a*c - b*s; k1 = a*s + b*c;
}
// D12P24-P25: Symmetric INT8 KV-prefix quantizer & dequantizer
inline float cag_quantize_kv_i8(const float* in, int8_t* out, u32 n) {
  float mx=0.f; for (u32 i=0;i<n;++i) { float a=std::fabs(in[i]); if (a>mx) mx=a; }
  float sc = mx>1e-7f ? (mx/127.f) : 1.f, inv=1.f/sc;
  for (u32 i=0;i<n;++i) {
    int q=int(std::round(in[i]*inv));
    out[i]=int8_t(q>127?127:(q<-127?-127:q));
  }
  return sc;
}
inline void cag_dequant_kv_i8(const int8_t* in, float* out, u32 n, float sc) {
  for (u32 i=0;i<n;++i) out[i]=float(in[i])*sc;
}
// D12P26-P30: Tenant isolation hash, compression ratio, prefetch queue, merge & evict bytes
inline u64 tenant_prefix_key(u32 tenant_id, u64 raw_prefix_h) {
  return raw_prefix_h ^ (u64(tenant_id) * 0x9E3779B97F4A7C15ull);
}
inline u32 cag_compress_ratio_x100(u64 raw_b, u64 comp_b) { return comp_b ? u32((raw_b*100ull)/comp_b) : 0u; }
struct PrefetchQueue8 {
  u32 ids[8]{}; u8 hd=0, tl=0, cnt=0;
  bool enqueue(u32 id) { if (cnt>=8u) return false; ids[tl++&7u]=id; ++cnt; return true; }
  bool pop(u32& id) { if (!cnt) return false; id=ids[hd++&7u]; --cnt; return true; }
};
inline bool cag_can_merge_segs(u32 end_a, u32 start_b, u32 sig_a, u32 sig_b) { return end_a==start_b && sig_a==sig_b; }
inline u64 cag_evict_needed(u64 need_b, u64 free_b) { return need_b > free_b ? (need_b - free_b) : 0ull; }
} // namespace tr::d12
