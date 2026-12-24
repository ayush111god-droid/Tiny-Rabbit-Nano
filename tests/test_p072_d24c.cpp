#include <cstdio>
#include <cmath>
#include "d24_math_c2.hpp"
using namespace tr::d24;

int main() {
  int pass = 0;
  MathProofRing8 log;
  log.record({1u, 1u, 0xAAu, 0xAAu, 1u});
  u32 h1 = math_proof_checksum(log);
  log.record({2u, 2u, 0xBBu, 0xBBu, 1u});
  if (h1 != math_proof_checksum(log) && log.count == 2u) ++pass;

  if (chakravala_pell_check(8, 3, 7) && chakravala_pell_check(649, 180, 13) &&
      !chakravala_pell_check(5, 2, 7)) ++pass;

  if (numeric_close(3.1415926, 3.1415927, 1e-6, 1e-6) &&
      ghanapatha_identity_check(2.0, newton_sqrt(2.0, 8u) * newton_sqrt(2.0, 8u), 1e-9)) ++pass;

  u32 n=0; double mean=0.0, m2=0.0;
  welford_step(n, mean, m2, 2.0); welford_step(n, mean, m2, 4.0); welford_step(n, mean, m2, 6.0);
  if (numeric_close(mean, 4.0, 1e-9, 1e-9) && numeric_close(welford_variance(n, m2), 4.0, 1e-9, 1e-9)) ++pass;

  if (darwin_godel_solver_upgrade(1e-7, 1e-6, 100u, 100u) &&
      darwin_godel_solver_upgrade(1e-6, 1e-6, 80u, 100u) &&
      !darwin_godel_solver_upgrade(1e-6, 1e-6, 95u, 100u)) ++pass;

  // 1.5 * 2.0 = 3.0 in Q16.16
  if (esp32_fixed_q16_mul(98304, 131072) == 196608) ++pass;

  const double v[3] = {1.0, -2.5, 3.25};
  if (no_nan_inf_vec(v, 3u) && interval_contains(1.41, 1.42, sulba_sqrt2_baudhayana()) &&
      interval_width_ok(1.41, 1.42, 0.02)) ++pass;

  MathHealthSummary ok{6u, 0u, 4u, 0u}, bad{6u, 1u, 4u, 0u};
  if (math_health_ok(ok) && !math_health_ok(bad)) ++pass;

  if (pramana_math_cert_gate(true, true, true) && !pramana_math_cert_gate(true, false, true)) ++pass;

  if (domain24_full_lock()) ++pass;

  std::printf("Phase 072 (D24-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
