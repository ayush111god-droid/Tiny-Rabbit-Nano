#include <cstdio>
#include <cmath>
#include "d29_obs_b2.hpp"
using namespace tr::d29;

int main() {
  int pass = 0;
  BenchSuite8 bs;
  bs.add({1u, 910u, 900u, 30u}); bs.add({2u, 890u, 900u, 45u});
  if (bs.mean_score_pm() == 900u && bs.no_regression(10u) && !bs.no_regression(5u)) ++pass;

  const float r[2] = {2.f, 8.f};
  if (std::fabs(geom_mean_speedup(r, 2u) - 4.f) < 1e-4f) ++pass;

  if (welch_t_stat(10.f, 1.f, 25u, 8.f, 1.f, 25u) > 5.f) ++pass;

  if (zscore_anomaly(130.f, 100.f, 10.f, 3.f) && !zscore_anomaly(115.f, 100.f, 10.f, 3.f)) ++pass;

  if (bench_contamination_clean(10u, 25u) && !bench_contamination_clean(40u, 25u)) ++pass;

  AlertRing8 ar;
  ar.fire({10u, 2u, 0u, 100u}); ar.fire({11u, 2u, 1u, 120u});
  if (ar.count == 2u && ar.active_critical() == 1u) ++pass;

  if (slo_burn_rate_alert(0.05f, 0.01f, 3.f) && !slo_burn_rate_alert(0.02f, 0.01f, 3.f)) ++pass;

  if (bench_seed_repro_ok(42u, 42u, 0xAAu, 0xAAu) && !bench_seed_repro_ok(42u, 42u, 0xAAu, 0xBBu)) ++pass;

  if (esp32_cpu_headroom_ok(700u, 850u) && bench_variance_stable(2.f, 100.f, 0.05f)) ++pass;

  if (obs_b_self_check()) ++pass;

  std::printf("Phase 086 (D29-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
