#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d09 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D09P21: 256B-aligned VRAM linear sub-allocator
struct GpuSubAllocator {
  u64 cap=0, cur=0;
  bool alloc(u64 b, u64& off) {
    u64 a=(cur+255ull)&~255ull;
    if (a+b>cap) return false;
    off=a; cur=a+b; return true;
  }
  void reset() { cur=0; }
  u64 free_bytes() const { return cap>=cur ? cap-cur : 0; }
};
// D09P22: 16-slot shader pipeline cache
struct PipelineCache16 {
  u32 keys[16]{}, hnd[16]{}; u8 ok[16]{}, nxt=0; u32 hits=0, misses=0;
  void put(u32 k, u32 h) { u8 s=nxt++&15u; keys[s]=k; hnd[s]=h; ok[s]=1; }
  int find(u32 k) {
    for (int i=0;i<16;++i) if (ok[i]&&keys[i]==k) { ++hits; return int(hnd[i]); }
    ++misses; return -1;
  }
};
// D09P23-P25: Hazard barrier, push constants & GPU/CPU layer split
inline bool needs_barrier(u32 pw, u32 ra, u32 rb, u32 nw) { return pw==ra||pw==rb||pw==nw; }
struct PushConst32 { u32 dims[4]{}; float scales[4]{}; };
inline u32 gpu_layer_offload_count(u32 tot, u32 fm, u32 lm) { return !lm ? 0u : (fm/lm>tot ? tot : fm/lm); }
// D09P26: FlashAttention-style tiled online softmax reference
inline void gpu_flash_attn_ref(const float* q, const float* K, const float* V, float* out, u32 T, u32 d) {
  for (u32 i=0;i<d;++i) out[i]=0.f;
  float m=-1e30f, l=0.f, isd=1.f/std::sqrt(float(d?d:1u));
  for (u32 t=0;t<T;++t) {
    float sc=0.f; for (u32 i=0;i<d;++i) sc+=q[i]*K[t*d+i]; sc*=isd;
    float mn=sc>m?sc:m, al=std::exp(m-mn), bt=std::exp(sc-mn);
    for (u32 i=0;i<d;++i) out[i]=out[i]*al+bt*V[t*d+i];
    l=l*al+bt; m=mn;
  }
  if (l>1e-7f) { float inv=1.f/l; for (u32 i=0;i<d;++i) out[i]*=inv; }
}
// D09P27-P30: LoRA ref, shared-mem fit, dispatch merge & queue select
inline void gpu_lora_add_ref(const float* x, const float* A, const float* B, float* y, u32 id, u32 r, u32 od, float sc) {
  float mid[16]{}; u32 rk=r>16u?16u:r;
  for (u32 j=0;j<rk;++j) { float s=0.f; for (u32 i=0;i<id;++i) s+=A[j*id+i]*x[i]; mid[j]=s; }
  for (u32 o=0;o<od;++o) { float s=0.f; for (u32 j=0;j<rk;++j) s+=B[o*rk+j]*mid[j]; y[o]+=sc*s; }
}
inline bool shared_mem_fits(u32 tm, u32 tn, u32 tk, u32 eb, u32 mx) { return (tm*tk+tk*tn)*eb<=mx; }
inline bool can_merge_dispatches(u32 h1, u32 h2, bool haz) { return h1==h2 && !haz; }
enum class GpuQueue : u8 { COMPUTE=0, TRANSFER=1, GRAPHICS=2 };
inline GpuQueue select_gpu_queue(bool cp, bool ax) { return (cp&&ax)?GpuQueue::TRANSFER:GpuQueue::COMPUTE; }
} // namespace tr::d09
