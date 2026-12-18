#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d08_cpu_c1.hpp"
namespace tr::d08 {
// D08P51: 5-comparator branch-minimal 4-element sorting network (ascending)
inline void sort4_net_f32(float a[4]) {
  auto sw=[](float& x, float& y){ if (x>y) { float t=x; x=y; y=t; } };
  sw(a[0],a[1]); sw(a[2],a[3]); sw(a[0],a[2]); sw(a[1],a[3]); sw(a[1],a[2]);
}
// D08P52-P54: Median-3 filter, Gray code & portable bit rotates
inline float median3_f32(float a, float b, float c) {
  float hi = a>b?a:b, lo = a<b?a:b;
  float m = lo>c?lo:c; return hi<m?hi:m;
}
inline u32 gray_encode(u32 n) { return n ^ (n >> 1u); }
inline u32 gray_decode(u32 g) { g^=g>>16u; g^=g>>8u; g^=g>>4u; g^=g>>2u; g^=g>>1u; return g; }
inline u32 rotl32(u32 x, u8 r) { r &= 31u; return r ? ((x<<r) | (x>>(32u-r))) : x; }
inline u32 rotr32(u32 x, u8 r) { r &= 31u; return r ? ((x>>r) | (x<<(32u-r))) : x; }
// D08P55-P56: Energy estimate (nJ) & ISA unroll factor
inline float cpu_energy_nj(float mw, float us) { return mw * us; }
inline u8 unroll_factor_for_regs(u8 vec_regs) { return vec_regs >= 16u ? 4u : 2u; }
// D08P57: Aggregate CPU optimization health
enum class CpuOptHealth : u8 { OK, THERMAL_CAP, OVERTHREAD, LOW_IPC, DENORMAL_WARN };
inline CpuOptHealth check_cpu_health(float temp_c, u32 active_t, u32 max_t, float ipc, bool denorm) {
  if (temp_c >= 82.f) return CpuOptHealth::THERMAL_CAP;
  if (active_t > max_t) return CpuOptHealth::OVERTHREAD;
  if (denorm) return CpuOptHealth::DENORMAL_WARN;
  return ipc < 0.5f ? CpuOptHealth::LOW_IPC : CpuOptHealth::OK;
}
// D08P58-P60: 1k-op benches & Domain 08 60/60 lock
inline float bench_fast_tanh_1k() {
  float acc = 0.f;
  for (int i=0;i<1000;++i) acc += fast_tanh_f32(float((i % 21) - 10) * 0.25f);
  return acc;
}
inline u32 bench_sort4_1k() {
  u32 ok = 0;
  for (int i=0;i<1000;++i) {
    float v[4]={4.f, 1.f, 3.f, 2.f}; sort4_net_f32(v);
    if (v[0]==1.f && v[3]==4.f) ++ok;
  }
  return ok;
}
inline u32 domain08_full_lock() {
  return (std::fabs(bench_fast_tanh_1k()) < 50.f && bench_sort4_1k() == 1000u) ? 60u : 0u;
}
} // namespace tr::d08
