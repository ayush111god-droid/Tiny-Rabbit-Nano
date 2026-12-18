#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d09 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D09P41: Vulkan specialization constants & FNV-1a pipeline hash
struct VkSpecConst4 {
  u32 wg_x=64, wg_y=1, wg_z=1, sg_sz=32;
  u32 hash() const {
    u32 h=2166136261u, v[4]={wg_x,wg_y,wg_z,sg_sz};
    for (int i=0;i<4;++i) { h^=v[i]; h*=16777619u; }
    return h;
  }
};
// D09P42: Portable subgroup/warp sum & max reduction references
inline float sg_reduce_sum(const float* a, u32 n) { float s=0.f; for (u32 i=0;i<n;++i) s+=a[i]; return s; }
inline float sg_reduce_max(const float* a, u32 n) {
  float m=n?a[0]:-1e30f; for (u32 i=1;i<n;++i) if (a[i]>m) m=a[i]; return m;
}
// D09P43: BitNet b1.58 ternary {-1,0,+1} GPU GEMV reference
inline void gpu_bitnet_gemv_ref(const int8_t* W, const float* x, float* y, u32 R, u32 C, float sc) {
  for (u32 r=0;r<R;++r) {
    float acc=0.f;
    for (u32 c=0;c<C;++c) { int8_t w=W[r*C+c]; if (w>0) acc+=x[c]; else if (w<0) acc-=x[c]; }
    y[r]=acc*sc;
  }
}
// D09P44-P46: Fused RMSNorm, RoPE pair rotation & SwiGLU references
inline void gpu_rmsnorm_ref(const float* x, const float* w, float* y, u32 n, float eps=1e-5f) {
  float ss=0.f; for (u32 i=0;i<n;++i) ss+=x[i]*x[i];
  float inv=1.f/std::sqrt(ss/float(n?n:1u)+eps);
  for (u32 i=0;i<n;++i) y[i]=x[i]*inv*w[i];
}
inline void gpu_rope_apply_ref(float* q, u32 d, float th) {
  float cs=std::cos(th), sn=std::sin(th);
  for (u32 i=0;i+1<d;i+=2) { float a=q[i], b=q[i+1]; q[i]=a*cs-b*sn; q[i+1]=a*sn+b*cs; }
}
inline void gpu_swiglu_ref(const float* g, const float* u, float* y, u32 n) {
  for (u32 i=0;i<n;++i) y[i]=(g[i]/(1.f+std::exp(-g[i])))*u[i];
}
// D09P47-P50: Descriptor ring, staging pool, occupancy & roofline
struct DescSetRing8 {
  u32 gen=0; u8 cur=0;
  u8 next() { u8 s=cur; cur=(cur+1u)&7u; if (!cur) ++gen; return s; }
};
struct StagingPool {
  u32 cap=0, used=0, dirty_hi=0;
  bool alloc(u32 b, u32& off) {
    u32 a=(used+63u)&~63u; if (a+b>cap) return false;
    off=a; used=a+b; if (used>dirty_hi) dirty_hi=used; return true;
  }
  void reset() { used=0; dirty_hi=0; }
};
inline u32 occupancy_pct(u32 aw, u32 mw) { return !mw ? 0u : ((aw*100u)/mw>100u ? 100u : (aw*100u)/mw); }
inline bool roofline_compute_bound(float fl, float by, float ridge) { return by>0.f && (fl/by)>=ridge; }
} // namespace tr::d09
