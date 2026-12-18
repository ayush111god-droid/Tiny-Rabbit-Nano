#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
namespace tr::d05 {
using i8=int8_t; using u8=uint8_t; using i32=int32_t; using u32=uint32_t;
// D05P01-P02: BitNet b1.58 absmean scale & ternary quant
inline float absmean_scale(const float* w, u32 n) {
  float s=0.f; for (u32 i=0; i<n; ++i) s += std::fabs(w[i]);
  float m = n ? s/float(n) : 0.f; return m > 1e-7f ? m : 1e-7f;
}
inline i8 quantize_ternary_val(float w, float g) {
  float v = w / g; return v >= .5f ? i8(1) : (v <= -.5f ? i8(-1) : i8(0));
}
// D05P03-P04: Pingala Base-3 5-trits-per-byte (1.60 bpw)
inline u8 pack_trits_5_u8(const i8 t[5]) {
  u32 acc=0, p=1;
  for (int i=0; i<5; ++i) { u32 d = u32(t[i]+1); acc += (d>2u?2u:d)*p; p *= 3u; }
  return u8(acc);
}
inline void unpack_trits_5_u8(u8 b, i8 out[5]) {
  u32 v = b; for (int i=0; i<5; ++i) { out[i] = i8(int(v%3u)-1); v /= 3u; }
}
// D05P05-P06: 2-bit packing (4 trits/byte: 00=0, 01=+1, 11=-1)
inline u8 pack_trits_4_2bit(const i8 t[4]) {
  u8 b=0; for (int i=0; i<4; ++i) { u8 c=t[i]>0?1u:(t[i]<0?3u:0u); b|=u8(c<<(2*i)); }
  return b;
}
inline void unpack_trits_4_2bit(u8 b, i8 out[4]) {
  for (int i=0; i<4; ++i) { u8 c=(b>>(2*i))&3u; out[i]=c==1u?i8(1):(c==3u?i8(-1):i8(0)); }
}
// D05P07: Multiplier-free BitNet ternary x int8 dot
inline i32 ternary_dot_i8(const i8* w, const i8* x, u32 n) {
  i32 acc=0;
  for (u32 i=0; i<n; ++i) { if (w[i]>0) acc+=i32(x[i]); else if (w[i]<0) acc-=i32(x[i]); }
  return acc;
}
// D05P08-P10: Absmax i8 quant, rescale & sparsity
inline float quantize_row_absmax_i8(const float* x, i8* out, u32 n) {
  float mx=0.f; for (u32 i=0; i<n; ++i) { float a=std::fabs(x[i]); if (a>mx) mx=a; }
  float sc = mx>1e-7f ? mx/127.f : 1e-7f, inv = 1.f/sc;
  for (u32 i=0; i<n; ++i) { int v=int(std::lround(x[i]*inv)); out[i]=i8(v>127?127:(v<-127?-127:v)); }
  return sc;
}
inline float dequantize_i32_to_f32(i32 acc, float ws, float xs) { return float(acc)*ws*xs; }
inline float ternary_sparsity_ratio(const i8* w, u32 n) {
  if (!n) return 0.f;
  u32 z=0; for (u32 i=0; i<n; ++i) if (w[i]==0) ++z;
  return float(z)/float(n);
}
} // namespace tr::d05
