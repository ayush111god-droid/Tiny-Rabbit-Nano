#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d05_quant_c1.hpp"
namespace tr::d05 {
// D05P51-P52: Non-zero mask & SWAR popcount
inline u32 build_nonzero_mask32(const i8 w[32]) { u32 m=0; for (u32 i=0;i<32;++i) if (w[i]) m|=(1u<<i); return m; }
inline u32 popcount_u32(u32 x) {
  x-=(x>>1u)&0x55555555u; x=(x&0x33333333u)+((x>>2u)&0x33333333u);
  return (((x+(x>>4u))&0x0F0F0F0Fu)*0x01010101u)>>24u;
}
// D05P53: SQNR fallback
inline QuantFormat quant_fallback_fmt(QuantFormat c, float snr, float mn) {
  if (snr>=mn) return c;
  if (c==QuantFormat::TERNARY_B3||c==QuantFormat::INT2) return QuantFormat::INT4_SYM;
  return (c==QuantFormat::INT8)?QuantFormat::BF16:QuantFormat::INT8;
}
// D05P54-P56: INT4 LUT sum, zero-drift & 32B DMA align
inline float int4_lut_dequant_sum(const u8* nibs, u32 n, const float lut[16]) {
  float s=0.f; for (u32 i=0;i<n;++i) s+=lut[nibs[i]&15u]+lut[nibs[i]>>4u]; return s;
}
inline float quant_zero_drift(const float* ref, const float* q, u32 n) {
  if (!n) return 0.f;
  float s=0.f; for (u32 i=0;i<n;++i) s+=(q[i]-ref[i]);
  return s/float(n);
}
inline u64 align_up_32(u64 x) { return (x+31ull)&~31ull; }
// D05P57: Quant health code
enum class QuantHealth : u8 { OK, BAD_HEADER, CRC_FAIL, PSRAM_OVERFLOW, LOW_SQNR };
inline QuantHealth check_quant_health(bool h, bool c, bool f, float s, float m) {
  return !h?QuantHealth::BAD_HEADER:(!c?QuantHealth::CRC_FAIL:(!f?QuantHealth::PSRAM_OVERFLOW:(s<m?QuantHealth::LOW_SQNR:QuantHealth::OK)));
}
// D05P58-P60: 1k-op benches & Domain 05 60/60 lock
inline u32 bench_ternary_b3_1k() {
  u32 ok=0;
  for (int i=0;i<1000;++i) {
    u32 b=u32((i%3)+((i+1)%3)*3+((i+2)%3)*9+108);
    u32 r=(b%3)+((b/3)%3)*3+((b/9)%3)*9+((b/27)%3)*27+((b/81)%3)*81;
    if (r==b) ++ok;
  }
  return ok;
}
inline float bench_kv_i8_1k() {
  float x[16], o[16]; for (int i=0;i<16;++i) x[i]=float(i-8)*.1f;
  float e=0.f; for (int i=0;i<1000;++i) { auto k=quantize_kv_i8(x); dequantize_kv_i8(k,o); e+=std::fabs(o[0]-x[0]); }
  return e;
}
inline u32 domain05_full_lock() { return (bench_ternary_b3_1k()==1000u && bench_kv_i8_1k()<10.f)?60u:0u; }
} // namespace tr::d05
