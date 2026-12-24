#include <cstdio>
#include "d30_gov_b2.hpp"
using namespace tr::d30;

int main() {
  int pass = 0;
  SandboxTrial ok{1u, 0.80f, 0.85f, 1u, 1u, 1u}, bad{2u, 0.80f, 0.81f, 1u, 1u, 1u};
  if (darwin_godel_trial_passed(ok, 0.02f) && !darwin_godel_trial_passed(bad, 0.02f)) ++pass;

  if (canary_next_traffic_pm(0u, true) == 50u && canary_next_traffic_pm(50u, true) == 250u &&
      canary_next_traffic_pm(500u, true) == 1000u && canary_next_traffic_pm(250u, false) == 0u) ++pass;

  GovVote pass_v{3u, 0u, 3u, 0u}, veto_v{3u, 0u, 3u, 1u};
  if (gov_quorum_approved(pass_v) && !gov_quorum_approved(veto_v)) ++pass;

  if (!canary_auto_rollback(10u, 20u, 100u, 200u) && canary_auto_rollback(25u, 20u, 100u, 200u) &&
      canary_auto_rollback(10u, 20u, 250u, 200u)) ++pass;

  if (evo_compute_budget_ok(4000u, 1000u, 5000u) && !evo_compute_budget_ok(4500u, 1000u, 5000u)) ++pass;

  LineageTable8 lt;
  lt.add({1u, 0u, 0x11u, 0u, 1u}); lt.add({2u, 1u, 0x22u, 1u, 0u});
  if (lt.active_version() == 2u && lt.rollback_target(2u) == 1u) ++pass;

  if (dual_key_promote_ok(true, true, true) && !dual_key_promote_ok(true, false, true)) ++pass;

  if (drift_ceiling_ok(0.03f, 0.05f) && !drift_ceiling_ok(0.08f, 0.05f)) ++pass;

  if (shadow_output_match_pm(980u, 950u) && !shadow_output_match_pm(900u, 950u)) ++pass;

  if (gov_b_self_check()) ++pass;

  std::printf("Phase 089 (D30-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
