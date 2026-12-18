#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d06_kv_a1.hpp"
namespace tr::d06 {
// D06P11-P12: Fixed-head KV ring with sink
struct KvSlot8 { float k[8], v[8]; float imp; u32 pos; };
struct KvRing16 {
  KvSlot8 s[16]{}; u32 count=0, sink=2;
  void append(const float k[8], const float v[8], u32 pos) {
    u32 idx=map_sink_slot(pos, sink, 16u);
    for (int i=0;i<8;++i) { s[idx].k[i]=k[i]; s[idx].v[i]=v[i]; }
    s[idx].imp=0.f; s[idx].pos=pos; if (count<16u) ++count;
  }
};
// D06P13-P14: Scaled QK dot & FlashAttention online softmax
inline float kv_dot_qk(const float* q, const float* k, u32 d) {
  float a=0.f; for (u32 i=0;i<d;++i) a+=q[i]*k[i]; return a/std::sqrt(float(d?d:1u));
}
struct OnlineSoftmax {
  float m=-1e30f, l=0.f;
  float update(float sc) {
    float mn=sc>m?sc:m, al=std::exp(m-mn), bt=std::exp(sc-mn);
    l=l*al+bt; m=mn; return bt;
  }
};
// D06P15-P16: H2O importance & evictor
inline void kv_add_importance(KvRing16& r, u32 idx, float w) { if (idx<16u) r.s[idx].imp+=w; }
inline u32 kv_select_evict_h2o(const KvRing16& r, u32 rec) {
  u32 best=r.sink, lim=r.count; float bi=1e30f;
  for (u32 i=r.sink;i<lim;++i) {
    if (r.count>rec && i>=lim-rec) continue;
    if (r.s[i].imp<bi) { bi=r.s[i].imp; best=i; }
  }
  return best;
}
// D06P17-P19: GQA map, sliding causal mask & CoW clone
inline u16 kv_gqa_head_map(u16 qh, u16 nq, u16 nkv) { u16 g=(nkv&&nq>=nkv)?u16(nq/nkv):1u; return u16(qh/g); }
inline bool kv_sliding_mask(u32 q, u32 k, u32 sink, u32 win) { return k<=q && (k<sink || q-k<win); }
inline int kv_cow_clone_block(KvBlockPool32& p, u16 old) {
  if (!p.cow_needed(old)) return int(old);
  int nb=p.alloc(); if (nb>=0) p.dec_ref(old); return nb;
}
// D06P20: D06-A self-check
inline bool kv_a_self_check() {
  KvBlockPool32 p; int b=p.alloc(); p.inc_ref(u32(b));
  int nb=kv_cow_clone_block(p, u16(b)); p.dec_ref(u32(b)); p.dec_ref(u32(nb));
  return nb>=0 && nb!=b && p.free_count()==32u && map_sink_slot(18u,2u,16u)==4u;
}
} // namespace tr::d06
