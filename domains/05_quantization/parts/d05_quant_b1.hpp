#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <cstring>
namespace tr::d05 {
using i8=int8_t; using u8=uint8_t; using u16=uint16_t; using u32=uint32_t;
// D05P21: NF4 LUT
inline constexpr float NF4_LUT[16]={-1.f,-.6962f,-.5251f,-.3949f,-.2844f,-.1848f,-.0911f,0.f,.0796f,.1609f,.2461f,.3379f,.4407f,.5626f,.723f,1.f};
inline u8 quantize_nf4(float v) {
  u8 b=0; float bd=1e9f; for (u8 i=0;i<16;++i) { float d=std::fabs(v-NF4_LUT[i]); if (d<bd) { bd=d; b=i; } } return b;
}
inline float dequantize_nf4(u8 i) { return NF4_LUT[i&15u]; }
// D05P22: Asym group-32 INT4
struct QuantGroupI4Asym { float scale, min_v; u8 data[16]; };
inline QuantGroupI4Asym quantize_group_i4_asym(const float x[32]) {
  QuantGroupI4Asym g{}; float mn=x[0], mx=x[0];
  for (int i=1;i<32;++i) { if (x[i]<mn) mn=x[i]; if (x[i]>mx) mx=x[i]; }
  g.min_v=mn; g.scale=(mx-mn)>1e-7f?(mx-mn)/15.f:1e-7f; float inv=1.f/g.scale;
  for (int i=0;i<16;++i) {
    int a=int(std::lround((x[2*i]-mn)*inv)), b=int(std::lround((x[2*i+1]-mn)*inv));
    g.data[i]=u8(((a>15?15:(a<0?0:a))&15)|((b>15?15:(b<0?0:b))<<4));
  }
  return g;
}
inline void dequantize_group_i4_asym(const QuantGroupI4Asym& g, float o[32]) {
  for (int i=0;i<16;++i) { o[2*i]=g.min_v+float(g.data[i]&15)*g.scale; o[2*i+1]=g.min_v+float(g.data[i]>>4)*g.scale; }
}
// D05P23-P25: 2-bit quad & BF16
inline u8 pack_i2_quad(u8 a, u8 b, u8 c, u8 d) { return u8((a&3)|((b&3)<<2)|((c&3)<<4)|((d&3)<<6)); }
inline void unpack_i2_quad(u8 p, u8 o[4]) { for (int i=0;i<4;++i) o[i]=u8((p>>(2*i))&3); }
inline u16 f32_to_bf16(float f) { u32 u=0; std::memcpy(&u,&f,4); u+=0x7FFFu+((u>>16)&1u); return u16(u>>16); }
inline float bf16_to_f32(u16 b) { u32 u=u32(b)<<16; float f=0.f; std::memcpy(&f,&u,4); return f; }
// D05P26-P30: Hadamard-4, SmoothQuant, AWQ, clip, double-quant
inline void hadamard_4(float x[4]) {
  float a=x[0]+x[1], b=x[0]-x[1], c=x[2]+x[3], d=x[2]-x[3];
  x[0]=.5f*(a+c); x[1]=.5f*(b+d); x[2]=.5f*(a-c); x[3]=.5f*(b-d);
}
inline float smoothquant_scale(float am, float wm, float al) { return std::pow(am>1e-6f?am:1e-6f,al)/std::pow(wm>1e-6f?wm:1e-6f,1.f-al); }
inline float awq_salience_score(float mx, float wl2) { return mx*wl2; }
inline float clip_outlier(float v, float lim) { return v>lim?lim:(v<-lim?-lim:v); }
inline u8 double_quant_scale_u8(float sc, float ss) { int q=int(std::lround((sc/(ss>1e-7f?ss:1e-7f))*255.f)); return u8(q>255?255:(q<0?0:q)); }
} // namespace tr::d05
