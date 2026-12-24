#pragma once
#include <cstdint>
#include "d29_obs_a1.hpp"
namespace tr::d29 {
// D29P11-P14: Small sorted percentile estimator (up to 8 samples, zero heap)
inline u32 percentile_u32_8(const u32* in, u8 n, u8 pct) {
  if (n == 0u) return 0u;
  if (n > 8u) n = 8u;
  u32 a[8]{};
  for (u8 i = 0u; i < n; ++i) a[i] = in[i];
  for (u8 i = 1u; i < n; ++i) {
    u32 key = a[i]; u8 j = i;
    while (j > 0u && a[j - 1u] > key) { a[j] = a[j - 1u]; --j; }
    a[j] = key;
  }
  u32 idx = (u32(pct) * u32(n - 1u) + 50u) / 100u;
  return a[idx >= n ? (n - 1u) : idx];
}
// D29P15-P18: Energy per token (mJ), cache hit per-mille, log sampling & telemetry budget
inline float energy_mj_per_tok(float power_w, u32 elapsed_ms, u32 tokens) {
  return tokens > 0u ? (power_w * float(elapsed_ms) / float(tokens)) : 0.f;
}
inline u16 cache_hit_rate_pm(u32 hits, u32 total) {
  return total ? u16((u64(hits) * 1000ull) / u64(total)) : 0u;
}
inline bool trace_sample_keep(u32 trace_id, u16 rate_pm) { return (trace_id % 1000u) < rate_pm; }
inline bool telemetry_overhead_ok(u32 obs_us, u32 total_us, u16 max_pm) {
  return total_us == 0u || u64(obs_us) * 1000ull <= u64(total_us) * u64(max_pm);
}
// D29P19-P20: D29-A self-check
inline bool obs_a_self_check() {
  const u32 s[5] = {50u, 10u, 40u, 20u, 30u};
  return percentile_u32_8(s, 5u, 50u) == 30u && ttft_sla_ok(120u, 250u) &&
         telemetry_overhead_ok(20u, 1000u, 30u);
}
} // namespace tr::d29
