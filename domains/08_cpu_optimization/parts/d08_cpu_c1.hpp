#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
namespace tr::d08 {
using i16=int16_t; using i32=int32_t; using i64=int64_t; using u8=uint8_t; using u32=uint32_t; using u64=uint64_t;
// D08P41: Software flush-to-zero denormal guard
inline float flush_denormal(float x) { return (x > -1e-30f && x < 1e-30f) ? 0.f : x; }
// D08P42: Madhava-Kerala Q1.15 fixed-point sin/cos (rad in [-pi/2, pi/2])
inline i16 madhava_sin_q15(float x) {
  float x2 = x * x;
  float s = x * (1.f - x2 * (0.1666667f - x2 * 0.0083333f));
  int q = int(std::lround(s * 32767.f));
  return i16(q > 32767 ? 32767 : (q < -32768 ? -32768 : q));
}
inline i16 madhava_cos_q15(float x) {
  float x2 = x * x;
  float c = 1.f - x2 * (0.5f - x2 * 0.0416667f);
  int q = int(std::lround(c * 32767.f));
  return i16(q > 32767 ? 32767 : (q < -32768 ? -32768 : q));
}
// D08P43-P44: Saturating i16 add/sub & i32 MAC
inline i16 sat_add_i16(i16 a, i16 b) { i32 s=i32(a)+i32(b); return i16(s>32767?32767:(s<-32768?-32768:s)); }
inline i16 sat_sub_i16(i16 a, i16 b) { i32 s=i32(a)-i32(b); return i16(s>32767?32767:(s<-32768?-32768:s)); }
inline i32 sat_mac_i32(i32 acc, i32 a, i32 b) {
  i64 v = i64(acc) + i64(a) * i64(b);
  return v > 2147483647ll ? 2147483647 : (v < -2147483648ll ? (-2147483647 - 1) : i32(v));
}
// D08P45: Power-of-two checks & next power-of-two
inline bool is_pow2(u32 x) { return x && !(x & (x - 1u)); }
inline u32 next_pow2(u32 x) {
  if (x <= 1u) return 1u;
  --x; x |= x>>1u; x |= x>>2u; x |= x>>4u; x |= x>>8u; x |= x>>16u; return x + 1u;
}
// D08P46-P47: Pade [3/2] fast tanh & fast sigmoid (zero exp!)
inline float fast_tanh_f32(float x) {
  if (x > 3.f) return 1.f;
  if (x < -3.f) return -1.f;
  float x2 = x * x; return x * (27.f + x2) / (27.f + 9.f * x2);
}
inline float fast_sigmoid_f32(float x) { return 0.5f * (1.f + fast_tanh_f32(0.5f * x)); }
// D08P48-P50: IPC, branch mispred penalty & perf counters
inline float cpu_ipc(u64 insts, u64 cyc) { return cyc ? float(insts)/float(cyc) : 0.f; }
inline float branch_penalty_ns(u32 mispreds, u32 pipe_depth, float ghz) {
  return ghz > 1e-6f ? (float(mispreds) * float(pipe_depth)) / ghz : 0.f;
}
struct CpuPerfCounters { u64 ops=0, cycles=0; u32 stalls=0, vec_calls=0; };
} // namespace tr::d08
