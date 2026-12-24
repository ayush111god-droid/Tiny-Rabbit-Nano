#include <cstdio>
#include "d27_eval_c2.hpp"
using namespace tr::d27;

int main() {
  int pass = 0;
  EvalAuditRing8 log;
  log.record({1u, 20u, 3u, 0u, 10u});
  u32 h1 = eval_audit_checksum(log);
  log.record({2u, 21u, 2u, 1u, 20u});
  if (h1 != eval_audit_checksum(log) && log.count == 2u) ++pass;

  if (ghanapatha_judge_symmetry(1u, 2u) && ghanapatha_judge_symmetry(0u, 0u) &&
      !ghanapatha_judge_symmetry(1u, 1u)) ++pass;

  if (darwin_godel_eval_upgrade(0.04f, 0.05f, 0.85f, 0.85f) &&
      darwin_godel_eval_upgrade(0.05f, 0.05f, 0.88f, 0.85f) &&
      !darwin_godel_eval_upgrade(0.06f, 0.05f, 0.90f, 0.85f)) ++pass;

  if (sycophancy_free(true, false) && !sycophancy_free(true, true) &&
      !calibration_drift_alert(0.04f, 0.08f) && calibration_drift_alert(0.10f, 0.08f)) ++pass;

  if (eval_vajra_release_gate(true, true, true, true) &&
      !eval_vajra_release_gate(true, false, true, true)) ++pass;

  EvalHealthSummary ok{10u, 40u, 20u, 0u}, bad{10u, 90u, 20u, 0u};
  if (eval_health_ok(ok) && !eval_health_ok(bad)) ++pass;

  if (abstention_rate_healthy(2u, 20u, 150u) && !abstention_rate_healthy(5u, 20u, 150u)) ++pass;

  EvalLockHeader hdr = make_eval_lock_header(60u, h1);
  if (eval_lock_header_valid(hdr, h1) && !eval_lock_header_valid(hdr, h1 ^ 1u)) ++pass;

  if (sycophancy_free(false, true)) ++pass;

  if (domain27_full_lock()) ++pass;

  std::printf("Phase 081 (D27-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
