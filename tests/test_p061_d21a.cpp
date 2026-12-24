#include <cstdio>
#include <cmath>
#include "d21_plan_a2.hpp"
using namespace tr::d21;

int main() {
  int pass = 0;
  TaskPlan16 tp;
  tp.add(0u, 100u, 3u); tp.add(0u, 150u, 8u); tp.add(0b11u, 200u, 9u);
  if (plan_parallel_width(tp) == 2u && tp.next_ready_idx() == 1) ++pass;

  tp.mark_done(1u); tp.mark_done(0u);
  if (tp.next_ready_idx() == 2 && plan_remaining_ms(tp) == 200u &&
      plan_completion_pm(tp) == 666u) ++pass;

  if (react_next_state(0u, true, false, false) == 1u &&
      react_next_state(1u, true, false, false) == 2u &&
      react_next_state(2u, false, true, false) == 4u &&
      react_next_state(2u, false, false, true) == 5u) ++pass;

  if (std::fabs(agent_action_ev(0.8f, 10.f, 5.f) - 7.f) < 1e-4f &&
      agent_role_route(4u) == 4u && vajra_hitl_required(1u, true, false) &&
      !vajra_hitl_required(0u, false, false)) ++pass;

  const u16 deps[4] = {0u, 0b0001u, 0b0010u, 0b0100u};
  if (plan_critical_depth(deps, 4u) == 4u && agent_step_budget_ok(3u, 10u, 500u, 2000u)) ++pass;

  AgentPool8 pool; pool.register_agent(101u, 2u); pool.register_agent(102u, 3u);
  if (pool.dispatch(2u, 7u) == 101 && pool.dispatch(2u, 8u) == -1 &&
      pool.release(101u) && pool.dispatch(2u, 8u) == 101) ++pass;

  if (plan_replan_needed(1u, 0.1f) && !plan_replan_needed(0u, 0.2f) &&
      chanakya_escalation_tier(1u, false) == 1u && chanakya_escalation_tier(0u, true) == 3u) ++pass;

  if (std::fabs(goal_progress_velocity(3u, 30u) - 6.f) < 1e-4f &&
      plan_slack_ms(1000u, 400u, 350u) == 250u && plan_slack_ms(500u, 400u, 350u) == 0u) ++pass;

  const u16 cyc[2] = {0b10u, 0b01u};
  if (agent_conflict_resolve(5u, 2u, 5u, 1u) == 2u &&
      plan_cycle_free(deps, 4u) && !plan_cycle_free(cyc, 2u)) ++pass;

  if (plan_a_self_check()) ++pass;

  std::printf("Phase 061 (D21-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
