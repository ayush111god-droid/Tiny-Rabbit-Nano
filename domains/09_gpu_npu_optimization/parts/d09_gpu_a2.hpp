#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d09_gpu_a1.hpp"
namespace tr::d09 {
// D09P11: 4-lane subgroup wave reduction & XOR shuffle reference
inline float wave4_sum(const float v[4]) { return (v[0]+v[1])+(v[2]+v[3]); }
inline float wave4_max(const float v[4]) { float a=v[0]>v[1]?v[0]:v[1], b=v[2]>v[3]?v[2]:v[3]; return a>b?a:b; }
inline void wave4_shuffle_xor(const float in[4], float out[4], u8 mask) {
  for (u8 i=0;i<4;++i) out[i] = in[(i ^ mask) & 3u];
}
// D09P12: Tiled GPU-style GEMM reference (C[M*N] = A[M*K] * B[K*N])
inline void gpu_gemm_ref(const float* A, const float* B, float* C, u32 M, u32 N, u32 K) {
  for (u32 r=0;r<M;++r) for (u32 c=0;c<N;++c) {
    float s=0.f; for (u32 k=0;k<K;++k) s += A[r*K+k] * B[k*N+c];
    C[r*N+c] = s;
  }
}
// D09P13: GPU 2-bit packed ternary BitNet dot reference (4 trits/byte)
inline float gpu_bitnet2_dot_ref(const u8* packed, const float* x, u32 n_bytes, float scale) {
  float acc = 0.f;
  for (u32 i=0;i<n_bytes;++i) {
    u8 b = packed[i];
    for (u32 j=0;j<4;++j) {
      u8 c = (b >> (2u*j)) & 3u;
      if (c == 1u) acc += x[i*4u+j];
      else if (c == 3u) acc -= x[i*4u+j];
    }
  }
  return acc * scale;
}
// D09P14-P15: In-flight fence tracker & unified VRAM budget guard
struct FenceTracker {
  u32 submitted=0, completed=0, max_flight=3;
  u32 in_flight() const { return submitted - completed; }
  bool can_submit() const { return in_flight() < max_flight; }
  void on_submit() { ++submitted; }
  void on_complete() { if (completed < submitted) ++completed; }
};
inline bool vram_allows(u32 used_mb, u32 req_mb, u32 budget_mb) { return used_mb + req_mb <= budget_mb; }
// D09P16-P19: Shader spec hash, thermal duty cycle, TFLOPS & descriptor
inline u32 shader_spec_hash(u8 op, u16 wx, u16 wy, u8 dtype) {
  u32 h = 2166136261u;
  auto mix=[&](u32 v){ h ^= v; h *= 16777619u; };
  mix(op); mix(wx); mix(wy); mix(dtype); return h;
}
inline float gpu_thermal_duty(float temp_c) { return temp_c>=82.f ? 0.f : (temp_c>=72.f ? 0.65f : 1.f); }
inline float calc_tflops(u64 flops, u64 ns) { return ns ? float(flops) / (float(ns) * 1000.f) : 0.f; }
struct SsboBinding { u16 binding, flags; u32 offset, size; };
// D09P20: D09-A self-check
inline bool gpu_a_self_check() {
  GpuCaps esp32{};
  auto g = calc_dispatch(100, 50, 1, 16, 16, 1);
  return !should_offload_gpu(esp32, 1e6f, 1.f, 100.f, 20.f) && g.gx==7u && g.gy==4u && align_ssbo_256(300u)==512u;
}
} // namespace tr::d09
