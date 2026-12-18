#pragma once
#include <cstdint>
#include <cmath>
#include "d09_gpu_c1.hpp"
namespace tr::d09 {
// D09P51: 8-slot timeline semaphore / fence tracker
struct GpuFenceTracker8 {
  u64 sub[8]{}; u64 completed=0; u8 cnt=0;
  bool submit(u64 val) { if (cnt>=8u) return false; sub[cnt++]=val; return true; }
  void signal(u64 val) {
    if (val>completed) completed=val;
    u8 w=0; for (u8 i=0;i<cnt;++i) if (sub[i]>completed) sub[w++]=sub[i];
    cnt=w;
  }
  bool is_done(u64 val) const { return completed>=val; }
};
// D09P52-P53: Android UMA VRAM guard & thermal duty controller
struct VramBudgetGuard {
  u32 cap_mb=512, used_mb=0;
  bool reserve(u32 mb) { if (used_mb+mb>cap_mb) return false; used_mb+=mb; return true; }
  void release(u32 mb) { used_mb = used_mb>mb ? used_mb-mb : 0u; }
  u32 avail_mb() const { return cap_mb>=used_mb ? cap_mb-used_mb : 0u; }
};
inline float gpu_thermal_duty(float temp_c) {
  if (temp_c>=85.f) return 0.f;
  if (temp_c>=75.f) return 0.5f;
  return temp_c>=65.f ? 0.75f : 1.f;
}
// D09P54-P55: Paged KV append & symmetric INT4 nibble dequant ref
inline void gpu_kv_append_ref(float* page, u32 slot, const float* vec, u32 d) {
  for (u32 i=0;i<d;++i) page[slot*d+i]=vec[i];
}
inline void gpu_dequant_q4_ref(const u8* pk, float* out, u32 n_pairs, float sc) {
  for (u32 i=0;i<n_pairs;++i) {
    int lo=int(pk[i]&0x0Fu)-8, hi=int((pk[i]>>4)&0x0Fu)-8;
    out[2u*i]=float(lo)*sc; out[2u*i+1u]=float(hi)*sc;
  }
}
// D09P56-P59: Command batcher, telemetry, SPIR-V header & FNV-1a digest
struct CmdBatcher16 {
  u8 count=0, barriers=0;
  bool record(bool need_bar) {
    if (count>=16u) return false;
    ++count; if (need_bar) ++barriers; return true;
  }
  bool need_flush() const { return count>=12u; }
  void reset() { count=0; barriers=0; }
};
struct GpuTelemetry {
  u32 dispatches=0, fallbacks=0; float total_us=0.f, peak_us=0.f;
  void add(float us) { ++dispatches; total_us+=us; if (us>peak_us) peak_us=us; }
  float avg_us() const { return dispatches ? total_us/float(dispatches) : 0.f; }
};
struct VkMagicHeader {
  u32 magic=0x4B565254u; u16 ver=1, flags=0; u32 spv_bytes=0, crc=0;
  bool valid() const { return magic==0x4B565254u && ver>=1u && spv_bytes>0u; }
};
inline u32 gpu_checksum_u32(const u8* p, u32 n) {
  u32 h=2166136261u; for (u32 i=0;i<n;++i) { h^=p[i]; h*=16777619u; } return h;
}
// D09P60: Domain 09 full lock self-test
inline bool domain09_full_lock() {
  const int8_t W[4]={1,-1, 1,1}; const float x[2]={3.f,1.f}; float y[2]{};
  gpu_bitnet_gemv_ref(W, x, y, 2u, 2u, 0.5f);
  VkMagicHeader hdr; hdr.spv_bytes=64u;
  return std::fabs(y[0]-1.f)<1e-4f && std::fabs(y[1]-2.f)<1e-4f && hdr.valid() && gpu_thermal_duty(60.f)==1.f;
}
} // namespace tr::d09
