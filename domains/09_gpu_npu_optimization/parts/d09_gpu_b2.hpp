#pragma once
#include <cstdint>
#include <cmath>
#include <cstring>
#include "d09_gpu_b1.hpp"
namespace tr::d09 {
// D09P31: Portable IEEE-754 FP16 <-> FP32 software codec
inline u16 f32_to_f16(float f) {
  u32 x=0; std::memcpy(&x,&f,4);
  u32 s=(x>>16)&0x8000u, m=(x>>13)&0x3FFu; int e=int((x>>23)&0xFFu)-112;
  if (e<=0) return u16(s);
  return e>=31 ? u16(s|0x7C00u) : u16(s|(u32(e)<<10u)|m);
}
inline float f16_to_f32(u16 h) {
  u32 s=u32(h&0x8000u)<<16u, e=(h>>10)&0x1Fu, m=h&0x3FFu;
  u32 u = !e ? s : (e==31 ? (s|0x7F800000u|(m<<13u)) : (s|((e+112u)<<23u)|(m<<13u)));
  float f=0.f; std::memcpy(&f,&u,4); return f;
}
// D09P32-P34: Timestamp us, async transfer ring & power-capped workgroups
inline float gpu_ticks_to_us(u64 a, u64 b, float pns) { return b>=a ? float(b-a)*pns*0.001f : 0.f; }
struct AsyncTransferRing8 {
  u32 sz[8]{}; u8 hd=0, tl=0, cnt=0;
  bool enqueue(u32 s) { if (cnt>=8u) return false; sz[tl++&7u]=s; ++cnt; return true; }
  bool complete() { if (!cnt) return false; ++hd; --cnt; return true; }
  bool sync_needed() const { return cnt>=6u; } // D09P38
};
inline u32 power_cap_wg(u32 wg, u32 mw) {
  if (mw<500u) return wg/4u ? wg/4u : 1u;
  return mw<1500u ? (wg/2u ? wg/2u : 1u) : wg;
}
// D09P35-P37: Driver quirks, coalescing eff & fallback reason
enum GpuQuirk : u8 { Q_NONE=0, Q_ADRENO_UBWC=1, Q_MALI_SG16=2, Q_NO_I64_ATOM=4 };
inline float coalesce_efficiency(u32 id, u32 ac) { return ac ? (id>ac ? 1.f : float(id)/float(ac)) : 0.f; }
enum class GpuFallback : u8 { NONE=0, NO_VULKAN=1, TOO_SMALL=2, OOM_VRAM=3, THERMAL=4 };
inline GpuFallback classify_gpu_fallback(bool vk, bool vm, float du, bool wi) {
  if (!vk) return GpuFallback::NO_VULKAN;
  if (du<=0.f) return GpuFallback::THERMAL;
  if (!vm) return GpuFallback::OOM_VRAM;
  return wi ? GpuFallback::NONE : GpuFallback::TOO_SMALL;
}
// D09P39-P40: CPU/GPU numerical parity check & D09-B self-check
inline bool gpu_verify_parity(const float* g, const float* c, u32 n, float tol) {
  for (u32 i=0;i<n;++i) if (std::fabs(g[i]-c[i])>tol) return false;
  return true;
}
inline bool gpu_b_self_check() {
  GpuSubAllocator a{1024,0}; u64 o=0;
  return std::fabs(f16_to_f32(f32_to_f16(-3.5f))+3.5f)<1e-3f && a.alloc(100,o) && o==0u;
}
} // namespace tr::d09
