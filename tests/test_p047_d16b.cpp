#include <cstdio>
#include <cmath>
#include "d16_proc_b2.hpp"
using namespace tr::d16;

int main() {
  int pass = 0;
  ProcBinding4 b;
  b.bind(0u, 10u, 1u, 0xAAu); b.bind(1u, 11u, 2u, 0xBBu);
  if (b.all_bound(2u) && !b.all_bound(3u) && proc_param_type_ok(2u, 2u) && !proc_param_type_ok(1u, 2u)) ++pass;

  SkillDag8 dag; dag.add_node(0u); dag.add_node(0b01u); dag.add_node(0b10u);
  if (skill_dag_next_ready(dag, 0u) == 0 && skill_dag_next_ready(dag, 0b01u) == 1 &&
      skill_dag_next_ready(dag, 0b11u) == 2 && skill_dag_next_ready(dag, 0b111u) == -1) ++pass;

  if (proc_backoff_ms(0u, 50u, 1000u) == 50u && proc_backoff_ms(3u, 50u, 1000u) == 400u &&
      proc_backoff_ms(8u, 50u, 1000u) == 1000u) ++pass;

  RetryBudget rb{3u, 1u, 1500u, 2000u};
  if (proc_idempotency_key(1u, 2u, 3u) != proc_idempotency_key(1u, 2u, 4u) &&
      rb.can_retry(400u) && !rb.can_retry(600u)) ++pass;

  if (proc_branch_select(true, 4u, 7u) == 4u && proc_branch_select(false, 4u, 7u) == 7u &&
      proc_loop_guard(3u, 5u) && !proc_loop_guard(5u, 5u) &&
      proc_sandhi_merge(0b1101u, 0b0101u) && !proc_sandhi_merge(0b1001u, 0b0101u)) ++pass;

  ProcTraceRing8 tr;
  tr.push(1u, 0u, 10u, true); tr.push(1u, 1u, 12u, true);
  tr.push(1u, 2u, 14u, false); tr.push(1u, 3u, 11u, true);
  if (std::fabs(proc_trace_pass_rate(tr) - 0.75f) < 1e-4f &&
      proc_detect_drift(0.95f, 0.75f, 0.12f) && !proc_detect_drift(0.95f, 0.90f, 0.12f)) ++pass;

  if (proc_extract_macro_worth(4u, 3u) && !proc_extract_macro_worth(2u, 3u) &&
      std::fabs(proc_decay_unused(1.0f, 30u, 30.f) - 0.5f) < 1e-3f) ++pass;

  if (proc_conflict_priority(5u, true, 9u, false) == 1u &&
      proc_conflict_priority(5u, false, 9u, false) == 2u) ++pass;

  if (proc_sandbox_mode_required(2u, 10u) && !proc_sandbox_mode_required(1u, 5u) &&
      proc_checkpoint_resume_step(2u, 5u) == 3u &&
      proc_kalachakra_window_ok(2u, 22u, 4u) && !proc_kalachakra_window_ok(12u, 22u, 4u)) ++pass;

  if (proc_b_self_check()) ++pass;

  std::printf("Phase 047 (D16-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
