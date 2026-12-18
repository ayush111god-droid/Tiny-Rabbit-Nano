#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::d09 {
using i8=int8_t; using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D09P01: Hardware GPU capability descriptor
struct GpuCaps {
  bool has_vulkan=false, has_fp16=false, has_dp4a=false;
  u16 subgroup_sz=32, max_wg=256; u32 shared_bytes=16384, vram_mb=0;
};
// D09P02-P03: 3D dispatch grid & subgroup-aligned 2D workgroup selector
struct Dispatch3D { u32 gx, gy, gz; };
inline Dispatch3D calc_dispatch(u32 nx, u32 ny, u32 nz, u32 wx, u32 wy, u32 wz) {
  auto c=[](u32 n, u32 w){ return w ? (n + w - 1u) / w : 1u; };
  return {c(nx,wx), c(ny,wy), c(nz,wz)};
}
struct Wg2D { u16 wx, wy; };
inline Wg2D choose_wg_2d(u16 subgroup, u16 max_inv) {
  u16 wx = subgroup >= 32u ? 16u : 8u;
  u16 wy = u16(max_inv / wx); if (wy > 16u) wy = 16u; if (!wy) wy = 1u;
  return {wx, wy};
}
// D09P04-P05: Bank-conflict-free shared stride & occupancy ratio
inline u32 shared_padded_stride(u32 cols, u32 banks=32u) { return (banks && cols%banks==0u) ? (cols+1u) : cols; }
inline float gpu_occupancy(u32 sh_per_wg, u32 sh_total, u32 max_wgs) {
  if (!sh_per_wg || !max_wgs) return 0.f;
  u32 active = sh_total / sh_per_wg; if (active > max_wgs) active = max_wgs;
  return float(active) / float(max_wgs);
}
// D09P06: CPU-vs-GPU cost router (auto-disables on ESP32 / tiny ops)
inline bool should_offload_gpu(const GpuCaps& caps, float flops, float cpu_gflops, float gpu_gflops, float launch_us) {
  if (!caps.has_vulkan || gpu_gflops <= 0.f || cpu_gflops <= 0.f) return false;
  float t_cpu = flops / (cpu_gflops * 1e3f);
  float t_gpu = launch_us + flops / (gpu_gflops * 1e3f);
  return t_gpu < t_cpu;
}
// D09P07: Zero-malloc 16-slot GPU compute command ring
struct GpuCmd { u8 op; u16 gx, gy; u32 buf_a, buf_b, buf_out; };
struct CmdRing16 {
  GpuCmd q[16]{}; u8 head=0, tail=0, count=0;
  bool push(const GpuCmd& c) { if (count>=16u) return false; q[tail++&15u]=c; ++count; return true; }
  bool pop(GpuCmd& o) { if (!count) return false; o=q[head++&15u]; --count; return true; }
};
// D09P08-P10: Staging split count, subgroup ballot count & 256B Vulkan align
inline u32 staging_splits(u64 bytes, u64 max_stage) { return max_stage ? u32((bytes+max_stage-1ull)/max_stage) : 0u; }
inline u32 ballot_count32(u32 mask) {
  mask-=(mask>>1u)&0x55555555u; mask=(mask&0x33333333u)+((mask>>2u)&0x33333333u);
  return (((mask+(mask>>4u))&0x0F0F0F0Fu)*0x01010101u)>>24u;
}
inline u64 align_ssbo_256(u64 off) { return (off + 255ull) & ~255ull; }
} // namespace tr::d09
