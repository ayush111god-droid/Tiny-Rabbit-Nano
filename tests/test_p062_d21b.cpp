#include <cstdio>
#include <cmath>
#include "d21_plan_b2.hpp"
using namespace tr::d21;

int main() {
  int pass = 0;
  AgentBlackboard8 bb; bb.write(5u, 1u, 0xAAAAu, 1u); bb.write(5u, 2u, 0xBBBBu, 2u);
  if (bb.read(5u) == 0xBBBBu && bb.read(9u) == 0u) ++pass;

  AgentMailbox8 mb; mb.push({1u,2u,0u,11u}); mb.push({2u,3u,1u,22u});
  AgentMsg m1{}, m2{};
  if (mb.pop(m1) && m1.payload_hash == 11u && mb.pop(m2) && m2.payload_hash == 22u && mb.count == 0u) ++pass;

  const u32 dl[3]={500u, 200u, 350u}; const u8 act[3]={1u, 1u, 1u};
  if (plan_deadline_edf_idx(dl, act, 3u) == 1 && plan_contingency_branch(false, 4u, 9u) == 9u) ++pass;

  const u8 v[3]={1u, 2u, 2u};
  if (agent_quorum_vote(v, 3u) == 2u && plan_resource_fit(4096u, 8192u, 2u, 4u) &&
      !plan_resource_fit(9000u, 8192u, 2u, 4u)) ++pass;

  const u16 ld[3]={80u, 20u, 50u};
  if (agent_stagnation_detected(3u) && plan_rollback_to_step(5u, 2u) == 2u &&
      panini_kriya_goal_match(0b1101u, 0b0101u) && agent_load_balance_idx(ld, 3u) == 1) ++pass;

  PlanMilestone ms{1u, 0b0111u, 0u};
  if (!milestone_check(ms, 0b0011u) && milestone_check(ms, 0b0111u) && ms.reached == 1u) ++pass;

  if (agent_handoff_valid(0u, 2u, true) && !agent_handoff_valid(2u, 2u, true) &&
      std::fabs(plan_cost_overrun_pct(100u, 125u) - 25.f) < 1e-3f) ++pass;

  if (agent_watchdog_expired(5000u, 1000u, 3000u) && !agent_watchdog_expired(3000u, 1000u, 3000u) &&
      plan_merge_subgoal_ok(0b0011u, 0b1100u, 0b1111u) &&
      !plan_merge_subgoal_ok(0b0011u, 0b0010u, 0b0010u)) ++pass;

  if (agent_autonomy_level(95u, 0u) == 3u && agent_autonomy_level(80u, 2u) == 1u &&
      agent_autonomy_level(95u, 3u) == 0u && plan_retry_policy_ms(2u, 100u) == 400u &&
      kalachakra_schedule_due(1000u, 900u) && plan_b_digest(0x12u, 2u) != 0u) ++pass;

  if (plan_b_self_check()) ++pass;

  std::printf("Phase 062 (D21-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
