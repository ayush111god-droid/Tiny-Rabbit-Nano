#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::d07 {
using i8=int8_t; using u8=uint8_t; using u16=uint16_t; using i32=int32_t; using u32=uint32_t; using u64=uint64_t;
// D07P01: Power-of-2 alignment & pointer check
inline u64 align_up_pow2(u64 x, u64 a) { return (x + a - 1ull) & ~(a - 1ull); }
inline bool is_aligned_ptr(const void* p, size_t a) { return (reinterpret_cast<uintptr_t>(p) & (a - 1u)) == 0u; }
// D07P02: Roofline arithmetic intensity & memory-bound classifier
inline float roofline_ai(float flops, float bytes) { return bytes > 0.f ? flops / bytes : 0.f; }
inline bool is_memory_bound(float ai, float peak_gflops, float peak_gbps) {
  float ridge = peak_gbps > 1e-6f ? peak_gflops / peak_gbps : 1e9f;
  return ai < ridge;
}
// D07P03: L1/SRAM cache-fitting 2D tile geometry
struct Tile2D { u32 tm, tn, tk; };
inline Tile2D compute_l1_tile(u32 l1_bytes, u32 elem_bytes) {
  u32 elems = elem_bytes ? (l1_bytes / (3u * elem_bytes)) : 64u;
  u32 s = 8u; while ((s * 2u) * (s * 2u) <= elems && s < 64u) s *= 2u;
  return {s, s, s};
}
// D07P04: Ping-pong double-buffer DMA state machine
struct DoubleBufState {
  u8 front=0, back=1; bool dma_busy=false;
  void start_dma() { dma_busy = true; }
  void swap() { dma_busy = false; u8 t=front; front=back; back=t; }
};
// D07P05-P06: Strided gather & scatter
inline void strided_gather_f32(float* dst, const float* src, u32 n, u32 stride) {
  for (u32 i=0; i<n; ++i) dst[i] = src[i * stride];
}
inline void strided_scatter_f32(float* dst, const float* src, u32 n, u32 stride) {
  for (u32 i=0; i<n; ++i) dst[i * stride] = src[i];
}
// D07P07: In-register 4x4 float micro-transpose
inline void transpose_4x4(float m[16]) {
  for (int r=0; r<4; ++r) for (int c=r+1; c<4; ++c) { float t=m[r*4+c]; m[r*4+c]=m[c*4+r]; m[c*4+r]=t; }
}
// D07P08-P10: BW utilization, prefetch distance & zero-copy slice
inline float mem_bw_util(float achieved_gbps, float peak_gbps) {
  if (peak_gbps <= 1e-6f) return 0.f;
  float r = achieved_gbps / peak_gbps; return r > 1.f ? 1.f : (r < 0.f ? 0.f : r);
}
inline u32 prefetch_lines_hint(float lat_ns, float bw_gbps, u32 line_bytes) {
  u32 l = u32((lat_ns * bw_gbps) / float(line_bytes ? line_bytes : 64u) + 0.999f);
  return l ? l : 1u;
}
template<typename T> struct ZeroCopySlice { const T* ptr=nullptr; size_t len=0; };
} // namespace tr::d07
