#pragma once
#include <cstdint>
#include "d29_obs_b1.hpp"
namespace tr::d29 {
// D29P31-P34: 8-slot alert ring & burn-rate SLO alerting
struct AlertEvent { u16 metric_id=0; u8 sev=0, acked=0; u32 ts_ms=0; };
struct AlertRing8 {
  AlertEvent a[8]{}; u8 count=0;
  bool fire(const AlertEvent& e) { if (count >= 8u || e.metric_id == 0u) return false; a[count++] = e; return true; }
  u8 active_critical() const {
    u8 n=0; for (u8 i=0; i<count; ++i) if (a[i].sev >= 2u && !a[i].acked) ++n;
    return n;
  }
};
inline bool slo_burn_rate_alert(float cur_err_rate, float slo_err_budget, float mult) {
  return cur_err_rate > (slo_err_budget * mult);
}
// D29P35-P38: Seed reproducibility, ESP32 profiling headroom & cross-run variance check
inline bool bench_seed_repro_ok(u32 seed_a, u32 seed_b, u32 hash_a, u32 hash_b) {
  return seed_a == seed_b && hash_a != 0u && hash_a == hash_b;
}
inline bool esp32_cpu_headroom_ok(u16 cpu_busy_pm, u16 max_busy_pm) { return cpu_busy_pm <= max_busy_pm; }
inline bool bench_variance_stable(float std_dev, float mean, float max_cv) {
  return mean > 1e-6f && (std_dev / mean) <= max_cv;
}
// D29P39-P40: D29-B self-check
inline bool obs_b_self_check() {
  BenchSuite8 bs;
  bs.add({1u, 900u, 890u, 40u}); bs.add({2u, 880u, 885u, 55u});
  return bs.no_regression(10u) && bench_contamination_clean(5u, 20u) && esp32_cpu_headroom_ok(650u, 850u);
}
} // namespace tr::d29
