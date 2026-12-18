#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::d07 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D07P21-P22: Sliding window & 8-slot slab ring
struct StreamWindow {
  u64 off=0, win=4096, total=0;
  bool contains(u64 p, u64 n) const { return p>=off && (p+n)<=(off+win); }
  void slide_to(u64 p, u64 al) { off = al ? (p & ~(al-1ull)) : p; }
};
struct SlabDesc { u32 id; u64 off, len; u8 ready; };
struct SlabRing8 {
  SlabDesc s[8]{}; u8 head=0, tail=0, count=0;
  bool push(u32 id, u64 off, u64 len) { if (count>=8u) return false; s[tail++&7u]={id,off,len,1}; ++count; return true; }
  bool pop(SlabDesc& o) { if (!count) return false; o=s[head++&7u]; --count; return true; }
};
// D07P23-P25: Blocked 4x4 tile & 4-row-panel tiled GEMV
inline void pack_blocked_4x4(const float* s, u32 st, float d[16]) { for (u32 r=0;r<4;++r) for (u32 c=0;c<4;++c) d[r*4+c]=s[r*st+c]; }
inline void unpack_blocked_4x4(const float s[16], float* d, u32 st) { for (u32 r=0;r<4;++r) for (u32 c=0;c<4;++c) d[r*st+c]=s[r*4+c]; }
inline void gemv_tiled_f32(const float* A, const float* x, float* y, u32 rows, u32 cols) {
  u32 r=0;
  for (; r+3u<rows; r+=4u) {
    float s0=0,s1=0,s2=0,s3=0;
    for (u32 c=0;c<cols;++c) { float v=x[c]; s0+=A[r*cols+c]*v; s1+=A[(r+1)*cols+c]*v; s2+=A[(r+2)*cols+c]*v; s3+=A[(r+3)*cols+c]*v; }
    y[r]=s0; y[r+1]=s1; y[r+2]=s2; y[r+3]=s3;
  }
  for (; r<rows; ++r) { float s=0; for (u32 c=0;c<cols;++c) s+=A[r*cols+c]*x[c]; y[r]=s; }
}
// D07P26-P30: Read coalescing, bswap, XOR delta, zero count & codec
struct ReadSpan { u64 off, len; };
inline bool coalesce_reads(ReadSpan a, ReadSpan b, u64 gap, ReadSpan& m) {
  if (a.off>b.off) { ReadSpan t=a; a=b; b=t; }
  if (b.off > a.off+a.len+gap) return false;
  u64 ea=a.off+a.len, eb=b.off+b.len; m={a.off, (eb>ea?eb:ea)-a.off}; return true;
}
inline u32 byte_swap_u32(u32 v) { return ((v&0xFFu)<<24)|((v&0xFF00u)<<8)|((v>>8)&0xFF00u)|((v>>24)&0xFFu); }
inline void xor_delta_u8(const u8* p, const u8* c, u8* o, u32 n) { for (u32 i=0;i<n;++i) o[i]=u8(p[i]^c[i]); }
inline u32 count_zero_bytes(const u8* d, u32 n) { u32 z=0; for (u32 i=0;i<n;++i) if (!d[i]) ++z; return z; }
enum class XferCodec : u8 { RAW=0, RLE_ZERO=1, VARINT_DELTA=2 };
inline XferCodec choose_xfer_codec(float zf, bool mono) { return zf>=.45f?XferCodec::RLE_ZERO:(mono?XferCodec::VARINT_DELTA:XferCodec::RAW); }
} // namespace tr::d07
