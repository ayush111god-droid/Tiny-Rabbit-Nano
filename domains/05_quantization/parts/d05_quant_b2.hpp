#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d05_quant_b1.hpp"
namespace tr::d05 {
// D05P31: MSE clip search
inline float find_mse_clip_max(const float* x, u32 n) {
  float mx=0.f; for (u32 i=0;i<n;++i) { float a=std::fabs(x[i]); if (a>mx) mx=a; }
  float bt=mx, be=1e30f;
  for (int k=8;k<=10;++k) {
    float t=mx*(float(k)*.1f), sc=t>1e-7f?t/7.f:1e-7f, e=0.f;
    for (u32 i=0;i<n;++i) { float d=x[i]-std::round(clip_outlier(x[i],t)/sc)*sc; e+=d*d; }
    if (e<be) { be=e; bt=t; }
  }
  return bt;
}
// D05P32-P33: GPTQ OBS step & mixed-precision selector
inline float gptq_diag_update(float wj, float we, float hii, float hij) { return wj-(we/(std::fabs(hii)>1e-7f?hii:1e-7f))*hij; }
inline u8 select_mixed_bits(float sens, float ram) { return (sens>.8f&&ram<.85f)?8u:((sens<.25f||ram>.9f)?2u:4u); }
// D05P34-P35: Asym uint8 quant
struct AsymU8Params { float scale; u8 zp; };
inline AsymU8Params calibrate_asym_u8(float mn, float mx) {
  float sc=((mx-mn)>1e-7f?(mx-mn):1e-7f)/255.f; int z=int(std::lround(-mn/sc));
  return {sc, u8(z>255?255:(z<0?0:z))};
}
inline u8 quantize_u8_asym(float v, AsymU8Params p) { int q=int(std::lround(v/p.scale))+int(p.zp); return u8(q>255?255:(q<0?0:q)); }
inline float dequantize_u8_asym(u8 q, AsymU8Params p) { return float(int(q)-int(p.zp))*p.scale; }
// D05P36-P39: Stochastic round, BPW, BF16 pair & max err
inline i8 stochastic_round_i8(float v, u32 rng) {
  float fl=std::floor(v), u=float(rng&0xFFFFFFu)/16777216.f;
  int q=int(fl)+(u<(v-fl)?1:0); return i8(q>127?127:(q<-127?-127:q));
}
inline float superblock_bpw(float wb, float mb, u32 g) { return wb+(g?mb/float(g):0.f); }
inline u32 pack_bf16_pair(u16 lo, u16 hi) { return u32(lo)|(u32(hi)<<16u); }
inline float quant_max_abs_err(const float* a, const float* b, u32 n) {
  float mx=0.f; for (u32 i=0;i<n;++i) { float d=std::fabs(a[i]-b[i]); if (d>mx) mx=d; } return mx;
}
// D05P40: D05-B self-check
inline bool quant_b_self_check() {
  float h[4]={1.f,-2.f,3.f,.5f}, o[4]={1.f,-2.f,3.f,.5f}; hadamard_4(h); hadamard_4(h);
  for (int i=0;i<4;++i) if (std::fabs(h[i]-o[i])>1e-5f) return false;
  return std::fabs(bf16_to_f32(f32_to_bf16(3.14f))-3.14f)<.02f && dequantize_nf4(quantize_nf4(0.f))==0.f;
}
} // namespace tr::d05
