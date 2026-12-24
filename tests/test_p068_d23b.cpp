#include <cstdio>
#include <cmath>
#include "d23_code_b2.hpp"
using namespace tr::d23;

int main() {
  int pass = 0;
  BuildReport ok{0, 0u, 0u, 90u, 20000u}, warn{0, 0u, 1u, 90u, 20000u};
  if (build_gate_passed(ok, 65536u) && !build_gate_passed(warn, 65536u)) ++pass;

  TestSuiteResult ts{10u, 10u, 0u, 0u, 12u}, fail{10u, 9u, 1u, 0u, 12u};
  if (test_suite_green(ts) && test_pass_rate_pm(ts) == 1000u &&
      !test_suite_green(fail) && test_pass_rate_pm(fail) == 900u) ++pass;

  if (std::fabs(ochiai_suspiciousness(4u, 0u, 0u) - 1.f) < 1e-4f &&
      std::fabs(ochiai_suspiciousness(2u, 2u, 2u) - 0.5f) < 1e-4f) ++pass;

  if (anvaya_vyatireka_bisect_mid(10u, 20u) == 15u && anvaya_vyatireka_steps(16u) == 4u) ++pass;

  if (line_coverage_pm(85u, 100u) == 850u && mutation_score_pm(18u, 20u) == 900u) ++pass;

  if (perf_regression_ok(105u, 100u, 50u) && !perf_regression_ok(106u, 100u, 50u)) ++pass;

  DiagRing8 dr;
  dr.push({1u, 12u, 101u, 1u}); dr.push({1u, 18u, 202u, 2u});
  if (dr.count == 2u && dr.error_count() == 1u) ++pass;

  if (ub_bounds_safe(3u, 8u) && !ub_bounds_safe(8u, 8u) &&
      stack_frame_within_esp32(1024u, 4096u) && no_alloc_hotpath_ok(0u, false)) ++pass;

  if (pramana_code_proof_tier(true, true, true) == 3u &&
      pramana_code_proof_tier(false, true, true) == 0u &&
      diff_minimality_ok(24u, 100u)) ++pass;

  if (code_b_self_check()) ++pass;

  std::printf("Phase 068 (D23-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
