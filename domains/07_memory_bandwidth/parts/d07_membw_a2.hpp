#pragma once
#include <cstdint>
#include <cstddef>
#include "d07_membw_a1.hpp"
namespace tr::d07 {
// D07P11-P12: LEB128 varint & ZigZag signed codec
inline u32 varint_encode_u32(u32 v, u8 out[5]) {
  u32 n=0;
  while (v >= 0x80u) { out[n++] = u8((v & 0x7Fu) | 0x80u); v >>= 7u; }
  out[n++] = u8(v); return n;
}
inline u32 varint_decode_u32(const u8* in, u32& val) {
  val=0; u32 sh=0, i=0;
  for (; i<5u; ++i) { val |= u32(in[i] & 0x7Fu) << sh; if (!(in[i] & 0x80u)) return i+1u; sh += 7u; }
  return 5u;
}
inline u32 zigzag_enc(i32 v) { return (u32(v) << 1u) ^ u32(v >> 31); }
inline i32 zigzag_dec(u32 u) { return i32((u >> 1u) ^ (~(u & 1u) + 1u)); }
// D07P13: Lossless delta encode/decode
inline void delta_encode_i32(const i32* in, i32* out, u32 n) {
  if (!n) return;
  out[0] = in[0]; for (u32 i=1; i<n; ++i) out[i] = in[i] - in[i-1];
}
inline void delta_decode_i32(const i32* in, i32* out, u32 n) {
  if (!n) return;
  out[0] = in[0]; for (u32 i=1; i<n; ++i) out[i] = out[i-1] + in[i];
}
// D07P14: Sparse zero-run RLE pack/unpack (0x00, count)
inline u32 rle_zero_pack_i8(const i8* in, u32 n, u8* out, u32 cap) {
  u32 w=0, i=0;
  while (i<n && w<cap) {
    if (in[i]==0) {
      u8 run=0; while (i<n && in[i]==0 && run<255u) { ++i; ++run; }
      if (w+2u>cap) break;
      out[w++]=0u; out[w++]=run;
    } else { out[w++]=u8(in[i++]); }
  }
  return w;
}
inline u32 rle_zero_unpack_i8(const u8* in, u32 len, i8* out, u32 cap) {
  u32 r=0, w=0;
  while (r<len && w<cap) {
    if (in[r]==0u && r+1u<len) { u8 c=in[r+1u]; r+=2u; while (c-- && w<cap) out[w++]=0; }
    else { out[w++]=i8(in[r++]); }
  }
  return w;
}
// D07P15-P19: 12-bit pair pack, Panini Pratyahara range, word copy, SD est & savings
inline void pack_u12_pair(u16 a, u16 b, u8 o[3]) {
  o[0]=u8(a&0xFFu); o[1]=u8(((a>>8u)&0x0Fu)|((b&0x0Fu)<<4u)); o[2]=u8((b>>4u)&0xFFu);
}
inline void unpack_u12_pair(const u8 i[3], u16& a, u16& b) {
  a=u16(i[0]|(u16(i[1]&0x0Fu)<<8u)); b=u16((i[1]>>4u)|(u16(i[2])<<4u));
}
struct PratyaharaRange { u8 lo, hi; bool contains(u8 x) const { return x>=lo && x<=hi; } };
inline void copy_u32_words(u32* d, const u32* s, u32 n) { for (u32 i=0;i<n;++i) d[i]=s[i]; }
inline float sd_read_ms(u64 bytes, float mbps, float seek_ms) { return seek_ms + (mbps>0.f ? float(bytes)/(mbps*1000.f) : 0.f); }
inline float bw_saved_ratio(u64 raw, u64 comp) { return raw ? 1.f - float(comp)/float(raw) : 0.f; }
// D07P20: D07-A self-check
inline bool membw_a_self_check() {
  u8 buf[5]{}; u32 v=0, n=varint_encode_u32(zigzag_enc(-42), buf);
  return varint_decode_u32(buf, v)==n && zigzag_dec(v)==-42;
}
} // namespace tr::d07
