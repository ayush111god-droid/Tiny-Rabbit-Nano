#pragma once
#include <cstdint>
#include <cstddef>
#include "d07_membw_c1.hpp"
namespace tr::d07 {
// D07P51: AoS <-> SoA 2-channel u16 interleave/deinterleave
inline void interleave_u16(const u16* a, const u16* b, u16* out, u32 n) {
  for (u32 i=0;i<n;++i) { out[2*i]=a[i]; out[2*i+1]=b[i]; }
}
inline void deinterleave_u16(const u16* in, u16* a, u16* b, u32 n) {
  for (u32 i=0;i<n;++i) { a[i]=in[2*i]; b[i]=in[2*i+1]; }
}
// D07P52-P53: All-zero page skip detector & stride waste ratio
inline bool is_zero_page(const u8* d, u32 n) {
  u8 acc=0; for (u32 i=0;i<n;++i) acc |= d[i]; return acc == 0u;
}
inline float mem_stride_waste(u32 elem_b, u32 stride_b) {
  if (!stride_b || elem_b >= stride_b) return 0.f;
  return 1.f - float(elem_b) / float(stride_b);
}
// D07P54-P56: Ring free slots, effective read MB/s & SD wear-level bucket
inline u32 dma_ring_free(u32 cap, u32 head, u32 tail) { u32 used = tail - head; return used <= cap ? (cap - used) : 0u; }
inline float effective_read_mbps(u64 raw_bytes, float ms) { return ms > 1e-6f ? float(raw_bytes)/(ms*1000.f) : 0.f; }
inline u32 sd_wear_bucket(u32 slab_id, u32 epoch, u32 buckets) { return buckets ? ((slab_id + epoch) % buckets) : 0u; }
// D07P57: Aggregate memory bandwidth health code
enum class MemBwHealth : u8 { OK, BAD_FRAME, SCRATCH_OOM, THRASHING, IO_BOTTLENECK };
inline MemBwHealth check_membw_health(bool frm_ok, bool scr_ok, bool thrash, float util) {
  if (!frm_ok) return MemBwHealth::BAD_FRAME;
  if (!scr_ok) return MemBwHealth::SCRATCH_OOM;
  if (thrash) return MemBwHealth::THRASHING;
  return util > 0.92f ? MemBwHealth::IO_BOTTLENECK : MemBwHealth::OK;
}
// D07P58-P60: 1k-op benches & Domain 07 60/60 lock
inline u32 bench_bitpack_u4_1k() {
  const u8 in[8]={1,2,3,4,5,6,7,8}; u8 pk[4]{}, out[8]{}; u32 ok=0;
  for (int i=0;i<1000;++i) { bitpack_u4(in,pk,4u); bitunpack_u4(pk,out,4u); if (out[7]==8u) ++ok; }
  return ok;
}
inline u32 bench_interleave_1k() {
  const u16 a[4]={1,2,3,4}, b[4]={5,6,7,8}; u16 m[8]{}, oa[4]{}, ob[4]{}; u32 ok=0;
  for (int i=0;i<1000;++i) { interleave_u16(a,b,m,4u); deinterleave_u16(m,oa,ob,4u); if (ob[3]==8u) ++ok; }
  return ok;
}
inline u32 domain07_full_lock() { return (bench_bitpack_u4_1k()==1000u && bench_interleave_1k()==1000u) ? 60u : 0u; }
} // namespace tr::d07
