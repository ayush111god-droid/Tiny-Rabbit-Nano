#pragma once
#include <cstdint>
#include <cmath>
#include "d23_code_a2.hpp"
namespace tr::d23 {
// D23P21-P24: Build report, test suite metrics & green gate
struct BuildReport { i32 exit_code=0; u16 errors=0, warnings=0; u32 build_ms=0, bin_bytes=0; };
inline bool build_gate_passed(const BuildReport& r, u32 max_bin_bytes) {
  return r.exit_code == 0 && r.errors == 0u && r.warnings == 0u && r.bin_bytes <= max_bin_bytes;
}
struct TestSuiteResult { u16 total=0, passed=0, failed=0, skipped=0; u32 duration_ms=0; };
inline u16 test_pass_rate_pm(const TestSuiteResult& t) {
  return t.total ? u16((u64(t.passed) * 1000ull) / u64(t.total)) : 0u;
}
inline bool test_suite_green(const TestSuiteResult& t) {
  return t.total > 0u && t.failed == 0u && t.passed == t.total;
}
// D23P25-P27: Ochiai fault localization & Anvaya-Vyatireka git-bisect
inline float ochiai_suspiciousness(u16 ef, u16 ep, u16 nf) {
  float denom = std::sqrt(float(u32(ef + nf) * u32(ef + ep)));
  return denom > 1e-6f ? (float(ef) / denom) : 0.f;
}
inline u32 anvaya_vyatireka_bisect_mid(u32 lo, u32 hi) { return lo + ((hi - lo) >> 1); }
inline u8 anvaya_vyatireka_steps(u32 n) {
  u8 s=0; u32 v = n > 1u ? (n - 1u) : 0u;
  while (v > 0u) { v >>= 1; ++s; }
  return s;
}
// D23P28-P30: Line coverage, mutation score & perf regression guard
inline u16 line_coverage_pm(u32 hit, u32 total) {
  return total ? u16((u64(hit) * 1000ull) / u64(total)) : 0u;
}
inline u16 mutation_score_pm(u16 killed, u16 total) {
  return total ? u16((u64(killed) * 1000ull) / u64(total)) : 0u;
}
inline bool perf_regression_ok(u32 cand_us, u32 base_us, u16 max_slow_pm) {
  if (base_us == 0u) return cand_us == 0u;
  return u64(cand_us) * 1000ull <= u64(base_us) * u64(1000u + max_slow_pm);
}
} // namespace tr::d23
