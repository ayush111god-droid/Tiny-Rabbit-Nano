#include <cstdio>
#include "d26_learn_c2.hpp"
using namespace tr::d26;

int main() {
  int pass = 0;
  DistillAuditRing8 log;
  log.record({10u, 0u, 1u, 200u, 100u});
  u32 h1 = distill_audit_checksum(log);
  log.record({20u, 1u, 1u, 150u, 200u});
  if (h1 != distill_audit_checksum(log) && log.count == 2u) ++pass;

  if (gluttony_campaign_stage_ok(0u, 5u, false) &&
      gluttony_campaign_stage_ok(2u, 5u, true) &&
      !gluttony_campaign_stage_ok(2u, 5u, false)) ++pass;

  if (ghanapatha_distill_fidelity(0.86f, 0.90f, 0.95f) &&
      !ghanapatha_distill_fidelity(0.80f, 0.90f, 0.95f)) ++pass;

  if (darwin_godel_checkpoint_promote(0.88f, 0.85f, true, true) &&
      !darwin_godel_checkpoint_promote(0.88f, 0.85f, false, true) &&
      !darwin_godel_checkpoint_promote(0.855f, 0.85f, true, true)) ++pass;

  if (lora_merge_norm_ok(0.4f, 1.0f) && !lora_merge_norm_ok(1.5f, 1.0f)) ++pass;

  if (termux_train_thermal_ok(410u, 430u) && !termux_train_thermal_ok(450u, 430u)) ++pass;

  LearnHealthSummary ok{2u, 0u, 8000u, 0u}, oob{2u, 0u, 16000u, 0u};
  if (learn_health_ok(ok) && !learn_health_ok(oob)) ++pass;

  if (!distill_rollback_needed(0u, 1.5f, 5.f) && distill_rollback_needed(1u, 1.5f, 5.f) &&
      distill_rollback_needed(0u, 6.f, 5.f)) ++pass;

  if (student_deploy_gate(true, true, true, true) && !student_deploy_gate(true, true, false, true)) ++pass;

  if (domain26_full_lock()) ++pass;

  std::printf("Phase 078 (D26-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
