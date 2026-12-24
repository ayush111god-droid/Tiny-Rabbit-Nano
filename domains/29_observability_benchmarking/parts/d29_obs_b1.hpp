#pragma once
#include <cstdint>
#include <cmath>
#include "d29_obs_a2.hpp"
namespace tr::d29 {
// D29P21-P24: Benchmark suite record, 8-suite scorecard & geometric mean speedup
struct BenchScore { u16 bench_id=0, score_pm=0, base_pm=0; u32 p95_ms=0; };
struct BenchSuite8 {
  BenchScore s[8]{}; u8 count=0;
  bool add(const BenchScore& x) { if (count >= 8u || x.bench_id == 0u) return false; s[count++] = x; return true; }
  bool no_regression(u16 max_drop_pm) const {
    for (u8 i = 0u; i < count; ++i)
      if (s[i].score_pm + max_drop_pm < s[i].base_pm) return false;
    return true;
  }
  u16 mean_score_pm() const {
    if (count == 0u) return 0u;
    u32 sum = 0u; for (u8 i = 0u; i < count; ++i) sum += s[i].score_pm;
    return u16(sum / count);
  }
};
inline float geom_mean_speedup(const float* ratios, u8 n) {
  if (n == 0u) return 0.f;
  double acc = 0.0;
  for (u8 i = 0u; i < n; ++i) {
    if (ratios[i] <= 0.f) return 0.f;
    acc += std::log(double(ratios[i]));
  }
  return float(std::exp(acc / double(n)));
}
// D29P25-P30: Welch t-stat, Z-score anomaly & benchmark contamination guard
inline float welch_t_stat(float m1, float v1, u16 n1, float m2, float v2, u16 n2) {
  if (n1 == 0u || n2 == 0u) return 0.f;
  float se = std::sqrt(v1 / float(n1) + v2 / float(n2));
  return se > 1e-6f ? ((m1 - m2) / se) : 0.f;
}
inline bool zscore_anomaly(float val, float mean, float sd, float z_thr) {
  return sd > 1e-6f && (std::fabs(val - mean) / sd) >= z_thr;
}
inline bool bench_contamination_clean(u16 overlap_pm, u16 max_overlap_pm) {
  return overlap_pm <= max_overlap_pm;
}
} // namespace tr::d29
