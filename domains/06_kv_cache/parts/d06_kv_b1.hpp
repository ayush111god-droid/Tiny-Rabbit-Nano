#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
namespace tr::d06 {
using i8=int8_t; using u8=uint8_t; using u16=uint16_t; using u32=uint32_t;
// D06P21: INT8 KV slot
struct KvSlotI8 { float ks, vs; i8 k[8], v[8]; };
inline float quant8_v8(const float x[8], i8 o[8]) {
  float mx=0.f; for (int i=0;i<8;++i) { float a=std::fabs(x[i]); if (a>mx) mx=a; }
  float sc=mx>1e-7f?mx/127.f:1e-7f, inv=1.f/sc;
  for (int i=0;i<8;++i) { int q=int(std::lround(x[i]*inv)); o[i]=i8(q>127?127:(q<-127?-127:q)); }
  return sc;
}
inline KvSlotI8 kv_pack_i8(const float k[8], const float v[8]) { KvSlotI8 s{}; s.ks=quant8_v8(k,s.k); s.vs=quant8_v8(v,s.v); return s; }
inline void kv_unpack_i8(const KvSlotI8& s, float k[8], float v[8]) { for (int i=0;i<8;++i) { k[i]=s.k[i]*s.ks; v[i]=s.v[i]*s.vs; } }
// D06P22: 4-bit KV slot
struct KvSlotI4 { float ks, vs; u8 k[4], v[4]; };
inline float quant4_v8(const float x[8], u8 o[4]) {
  float mx=0.f; for (int i=0;i<8;++i) { float a=std::fabs(x[i]); if (a>mx) mx=a; }
  float sc=mx>1e-7f?mx/7.f:1e-7f, inv=1.f/sc;
  for (int i=0;i<4;++i) {
    int a=int(std::lround(x[2*i]*inv)), b=int(std::lround(x[2*i+1]*inv));
    o[i]=u8((u8(a>7?7:(a<-7?-7:a))&15u)|(u8(b>7?7:(b<-7?-7:b))<<4u));
  }
  return sc;
}
inline KvSlotI4 kv_pack_i4(const float k[8], const float v[8]) { KvSlotI4 s{}; s.ks=quant4_v8(k,s.k); s.vs=quant4_v8(v,s.v); return s; }
inline void kv_unpack_i4(const KvSlotI4& s, float k[8], float v[8]) {
  auto sx=[](u8 n)->float{ i8 a=i8(n&15u); return float((a&8)?(a-16):a); };
  for (int i=0;i<4;++i) { k[2*i]=sx(s.k[i])*s.ks; k[2*i+1]=sx(s.k[i]>>4)*s.ks; v[2*i]=sx(s.v[i])*s.vs; v[2*i+1]=sx(s.v[i]>>4)*s.vs; }
}
// D06P23-P27: TRILOKA tier, offload hdr, CRC16, CLA donor & fork snap
enum class KvTier : u8 { L0_SRAM=0, L1_PSRAM=1, L2_SD_COLD=2 };
inline KvTier select_kv_tier(u32 age, float imp, float pr) { return (age<16u||imp>.5f)?KvTier::L0_SRAM:((pr>.8f&&age>64u)?KvTier::L2_SD_COLD:KvTier::L1_PSRAM); }
struct KvOffloadHeader { u32 magic=0x54524B56u, seq_id=0, blk=0; u16 layer=0, crc16=0; u8 tier=0, pad[3]{}; };
inline u16 kv_crc16(const u8* d, size_t n) {
  u16 c=0xFFFFu; for (size_t i=0;i<n;++i) { c^=u16(d[i])<<8u; for (int b=0;b<8;++b) c=(c&0x8000u)?u16((c<<1u)^0x1021u):u16(c<<1u); } return c;
}
inline u16 kv_cla_donor_layer(u16 l, u16 st) { return st>1u ? u16(l-(l%st)) : l; }
struct KvForkSnap { u32 seq_len; u16 n_blks; };
} // namespace tr::d06
