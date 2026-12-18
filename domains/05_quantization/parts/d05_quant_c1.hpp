#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
namespace tr::d05 {
using i8=int8_t; using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D05P41-P43: Vault header, byte calc & validator
enum class QuantFormat : u8 { FP32=0, BF16=1, INT8=2, INT4_SYM=3, INT4_ASYM=4, TERNARY_B3=5, INT2=6, NF4=7 };
struct QuantTensorHeader { u32 magic=0x54525135u, rows=0, cols=0, crc32=0; u16 group_sz=32; u8 fmt=0, flags=0; u32 rsv[3]{}; };
inline u64 quant_tensor_bytes(QuantFormat f, u64 e, u32 gs) {
  u64 g = gs ? (e+gs-1)/gs : 0;
  if (f==QuantFormat::FP32) return e*4;
  if (f==QuantFormat::BF16) return e*2;
  if (f==QuantFormat::INT8) return e+g*4;
  if (f==QuantFormat::INT4_ASYM) return (e+1)/2+g*8;
  if (f==QuantFormat::TERNARY_B3) return (e+4)/5+g*4;
  if (f==QuantFormat::INT2) return (e+3)/4+g*4;
  return (e+1)/2+g*4;
}
inline bool validate_quant_header(const QuantTensorHeader& h) {
  return h.magic==0x54525135u && h.rows && h.cols && h.fmt<=7u && h.group_sz>=8u && !(h.group_sz&(h.group_sz-1u));
}
// D05P44: IEEE CRC-32
inline u32 quant_crc32(const u8* d, size_t n) {
  u32 c=0xFFFFFFFFu;
  for (size_t i=0;i<n;++i) { c^=d[i]; for (int b=0;b<8;++b) c=(c&1u)?((c>>1u)^0xEDB88320u):(c>>1u); }
  return ~c;
}
// D05P45-P46: INT8 KV & LoRA delta quant
struct KvQuantI8 { float scale; i8 v[16]; };
inline float quantize_lora_delta_i8(const float* d, i8* o, u32 n) {
  float mx=0.f; for (u32 i=0;i<n;++i) { float a=std::fabs(d[i]); if (a>mx) mx=a; }
  float sc=mx>1e-7f?mx/127.f:1e-7f, inv=1.f/sc;
  for (u32 i=0;i<n;++i) { int q=int(std::lround(d[i]*inv)); o[i]=i8(q>127?127:(q<-127?-127:q)); }
  return sc;
}
inline KvQuantI8 quantize_kv_i8(const float x[16]) { KvQuantI8 k{}; k.scale=quantize_lora_delta_i8(x,k.v,16u); return k; }
inline void dequantize_kv_i8(const KvQuantI8& k, float o[16]) { for (int i=0;i<16;++i) o[i]=float(k.v[i])*k.scale; }
// D05P47-P50: Bias, ratio, PSRAM fit & calib
inline float dequant_bias_add(int32_t acc, float ws, float xs, float b) { return float(acc)*ws*xs+b; }
inline float quant_compression_ratio(u64 f, u64 p) { return p?float(f)/float(p):0.f; }
inline bool esp32_psram_fits(u64 b) { return b<=3670016ull; }
struct QuantCalibStats {
  float mn=1e30f, mx=-1e30f, absmax=0.f; u32 n=0;
  void observe(float v) { if (v<mn) mn=v; if (v>mx) mx=v; float a=std::fabs(v); if (a>absmax) absmax=a; ++n; }
};
} // namespace tr::d05
