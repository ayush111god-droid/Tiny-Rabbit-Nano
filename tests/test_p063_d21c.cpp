#include <cstdio>
#include <cmath>
#include "d21_plan_c2.hpp"
using namespace tr::d21;

int main() {
  int pass = 0;
  PlanAuditRing8 log;
  log.record({1u, 10u, 0u, 0u, 50u});
  u32 h1 = plan_audit_checksum(log);
  log.record({1u, 10u, 1u, 0u, 120u});
  if (h1 != plan_audit_checksum(log) && log.count == 2u) ++pass;

  if (agent_kill_switch_active(true, false, false) &&
      !agent_kill_switch_active(false, false, false) &&
      std::fabs(plan_makespan_speedup(600u, 200u) - 3.f) < 1e-4f) ++pass;

  if (plan_esp32_delegate_ok(4u, 16384u, true) && !plan_esp32_delegate_ok(2u, 16384u, true) &&
      ghanapatha_plan_verify(0b111u, 0b001u, 0b001u)) ++pass;

  if (std::fabs(agent_reward_credit(10.f, 3u, 10u) - 3.f) < 1e-4f &&
      plan_sandbox_dryrun_ok(true, true, true) && !plan_sandbox_dryrun_ok(false, true, true)) ++pass;

  if (darwin_godel_planner_upgrade(0.90f, 0.85f, 100.f, 100.f) &&
      darwin_godel_planner_upgrade(0.85f, 0.85f, 80.f, 100.f) &&
      !darwin_godel_planner_upgrade(0.85f, 0.85f, 95.f, 100.f)) ++pass;

  if (plan_sla_compliance_pm(19u, 20u) == 950u) ++pass;

  SwarmHealth ok{3u, 0u, 800u, 0u}, halted{3u, 0u, 800u, 1u};
  if (swarm_health_ok(ok) && !swarm_health_ok(halted) &&
      plan_checkpoint_restore_ok(0xABu, 0xABu)) ++pass;

  if (agent_permission_scoped(0b011u, 0b111u) && !agent_permission_scoped(0b101u, 0b011u) &&
      plan_escalation_summary_needed(2u, 0u) && !plan_escalation_summary_needed(1u, 1u)) ++pass;

  if (plan_deterministic_replay_ok(h1, h1) &&
      plan_final_commit_gate(true, true, true) && !plan_final_commit_gate(true, false, true)) ++pass;

  if (domain21_full_lock()) ++pass;

  std::printf("Phase 063 (D21-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
