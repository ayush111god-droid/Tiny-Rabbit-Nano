#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cmath>
#include "d08_cpu_a1.hpp"
namespace tr::d08 {
// D08P11-P12: 4-way unrolled dot & AXPY
inline float dot_f32_unroll4(const float* a, const float* b, u32 n) {
  float s0=0,s1=0,s2=0,s3=0; u32 i=0;
  for (; i+3u<n; i+=4u) { s0+=a[i]*b[i]; s1+=a[i+1]*b[i+1]; s2+=a[i+2]*b[i+2]; s3+=a[i+3]*b[i+3]; }
  float s=(s0+s1)+(s2+s3); for (; i<n; ++i) s+=a[i]*b[i]; return s;
}
inline void axpy_f32_unroll4(float a, const float* x, float* y, u32 n) {
  u32 i=0;
  for (; i+3u<n; i+=4u) { y[i]+=a*x[i]; y[i+1]+=a*x[i+1]; y[i+2]+=a*x[i+2]; y[i+3]+=a*x[i+3]; }
  for (; i<n; ++i) y[i]+=a*x[i];
}
// D08P13: Fast inverse sqrt (2x Newton)
inline float fast_inv_sqrt(float x) {
  if (x <= 0.f) return 0.f;
  u32 u=0; std::memcpy(&u,&x,4); u=0x5F3759DFu-(u>>1u);
  float y=0.f; std::memcpy(&y,&u,4);
  y=y*(1.5f-.5f*x*y*y); return y*(1.5f-.5f*x*y*y);
}
// D08P14-P16: Fast 2^x, SiLU & Horner
inline float fast_exp2_f32(float x) {
  if (x<-126.f) return 0.f;
  if (x>127.f) x=127.f;
  int k=int(std::floor(x)); float f=x-float(k);
  float p=1.f+f*(.693147f+f*(.240226f+f*.055504f));
  u32 bits=u32(k+127)<<23u; float pw=0.f; std::memcpy(&pw,&bits,4); return pw*p;
}
inline float fast_silu_f32(float x) { return x/(1.f+fast_exp2_f32(-x*1.442695f)); }
inline float horner_eval(const float* c, u32 deg, float x) {
  float r=c[deg]; for (int i=int(deg)-1;i>=0;--i) r=r*x+c[i]; return r;
}
// D08P17-P19: Reciprocal div, 8-bit rev & Morton 2D
inline u32 div_const_u32(u32 x, u32 m, u8 sh) { return u32((u64(x)*u64(m))>>sh); }
inline u8 bit_reverse_u8(u8 b) {
  b=u8(((b&0xF0u)>>4)|((b&0x0Fu)<<4)); b=u8(((b&0xCCu)>>2)|((b&0x33u)<<2)); return u8(((b&0xAAu)>>1)|((b&0x55u)<<1));
}
inline u32 morton_2d(u16 x, u16 y) {
  auto pt=[](u32 n)->u32{ n=(n|(n<<8))&0x00FF00FFu; n=(n|(n<<4))&0x0F0F0F0Fu; n=(n|(n<<2))&0x33333333u; return (n|(n<<1))&0x55555555u; };
  return pt(x)|(pt(y)<<1u);
}
// D08P20: D08-A self-check
inline bool cpu_a_self_check() {
  return peasant_mul_i32(-7,6)==-42 && pingala_pow_mod(2,10,1000)==24 &&
         crt_reconstruct_2(2,3,3,5)==8 && std::fabs(fast_inv_sqrt(4.f)-.5f)<1e-4f;
}
} // namespace tr::d08
