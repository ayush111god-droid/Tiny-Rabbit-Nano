#pragma once
#include <cstdint>
#include "d27_eval_b1.hpp"
namespace tr::d27 {
// D27P31-P33: 8-slot self-error taxonomy ring
struct SelfErrorEvent { u16 err_code=0, domain_id=0; u8 severity=0, recovered=0; u32 ts_ms=0; };
struct SelfErrorRing8 {
  SelfErrorEvent e[8]{}; u8 count=0;
  bool log(const SelfErrorEvent& x) { if (count >= 8u) return false; e[count++] = x; return true; }
  u8 unrecovered_count() const {
    u8 n=0; for (u8 i=0; i<count; ++i) if (!e[i].recovered) ++n;
    return n;
  }
};
// D27P34-P38: Pass@k, hallucination budget, reflection depth & confidence monotonicity
inline float pass_at_k_est(u16 n, u16 c, u16 k) {
  if (n == 0u || k == 0u || c == 0u) return 0.f;
  if (n - c < k) return 1.f;
  double miss = 1.0;
  for (u16 i = 0u; i < k; ++i) miss *= double(n - c - i) / double(n - i);
  return float(1.0 - miss);
}
inline bool hallucination_budget_ok(float hall_rate, float max_rate) { return hall_rate <= max_rate; }
inline bool reflection_depth_ok(u8 depth, u8 max_depth) { return depth <= max_depth; }
inline bool confidence_monotonic_ok(float easy_conf, float hard_conf) { return easy_conf >= hard_conf; }
// D27P39-P40: D27-B self-check
inline bool eval_b_self_check() {
  CalibBin4 cb{};
  calib_bin_add(cb, 0.9f, 1u); calib_bin_add(cb, 0.1f, 0u);
  return calib_ece_4(cb) <= 0.11f && hetvabhasa_self_clean(0u) && pass_at_k_est(5u, 2u, 2u) > 0.6f;
}
} // namespace tr::d27
