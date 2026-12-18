#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d05_quant_a1.hpp"
namespace tr::d05 {
using i16=int16_t;
// D05P11: INT4 nibble pair
inline u8 pack_i4_pair(i8 lo, i8 hi) { return u8((u8(lo)&0x0Fu)|(u8(hi)<<4u)); }
inline void unpack_i4_pair(u8 b, i8& lo, i8& hi) {
  i8 a=i8(b&0x0Fu), c=i8((b>>4u)&0x0Fu);
  lo=(a&8)?i8(a-16):a; hi=(c&8)?i8(c-16):c;
}
// D05P12-P15: Group-32 INT4 quant, dequant & fused dot
struct QuantGroupI4 { float scale; u8 data[16]; };
inline QuantGroupI4 quantize_group_i4_sym(const float x[32]) {
  QuantGroupI4 g{}; float mx=0.f;
  for (int i=0; i<32; ++i) { float a=std::fabs(x[i]); if (a>mx) mx=a; }
  g.scale = mx>1e-7f ? mx/7.f : 1e-7f; float inv = 1.f/g.scale;
  for (int i=0; i<16; ++i) {
    int q0=int(std::lround(x[2*i]*inv)), q1=int(std::lround(x[2*i+1]*inv));
    q0=q0>7?7:(q0<-7?-7:q0); q1=q1>7?7:(q1<-7?-7:q1);
    g.data[i]=pack_i4_pair(i8(q0),i8(q1));
  }
  return g;
}
inline void dequantize_group_i4_sym(const QuantGroupI4& g, float out[32]) {
  for (int i=0; i<16; ++i) { i8 l,h; unpack_i4_pair(g.data[i],l,h); out[2*i]=float(l)*g.scale; out[2*i+1]=float(h)*g.scale; }
}
inline float dot_q4_f32(const QuantGroupI4& g, const float x[32]) {
  float a=0.f;
  for (int i=0; i<16; ++i) { i8 l,h; unpack_i4_pair(g.data[i],l,h); a+=float(l)*x[2*i]+float(h)*x[2*i+1]; }
  return a*g.scale;
}
// D05P16-P17: Q1.15 fixed-point
inline i16 q15_from_f32(float v) { int q=int(std::lround(v*32767.f)); return i16(q>32767?32767:(q<-32768?-32768:q)); }
inline float q15_to_f32(i16 q) { return float(q)/32767.f; }
inline i16 q15_mul_sat(i16 a, i16 b) { i32 p=(i32(a)*i32(b)+16384)>>15; return i16(p>32767?32767:(p<-32768?-32768:p)); }
// D05P18-P20: Vedic sq, SQNR & check
inline i32 vedic_ekadhikena_sq(i32 n) { i32 a=n<0?-n:n; return (a%10==5)?((a/10)*(a/10+1)*100+25):(a*a); }
inline float quant_snr_db(const float* ref, const float* q, u32 n) {
  float s=0.f, e=0.f; for (u32 i=0; i<n; ++i) { float d=ref[i]-q[i]; s+=ref[i]*ref[i]; e+=d*d; }
  return e<1e-12f ? 99.f : 10.f*std::log10(s/e);
}
inline bool quant_a_self_check() {
  const i8 t[5]={-1,0,1,-1,1}; i8 u[5]{}; unpack_trits_5_u8(pack_trits_5_u8(t), u);
  for (int i=0; i<5; ++i) if (t[i]!=u[i]) return false;
  return vedic_ekadhikena_sq(35)==1225;
}
} // namespace tr::d05
