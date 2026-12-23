#include <cstdio>
#include <cmath>
#include "d15_reason_a2.hpp"
using namespace tr::d15;

int main() {
  int pass = 0;
  if (sizeof(ReasonStep) == 16u && uct_select_score(3.f, 4u, 16u) > uct_select_score(1.f, 4u, 16u) &&
      std::fabs(astar_f_score(2.f, 3.f, 1.5f) - 6.5f) < 1e-4f) ++pass;

  if (sat_eval_clause3(0b0010u, 1, 2, -3) && !sat_eval_clause3(0b0100u, 1, 2, -3)) ++pass;

  int64_t x=0, y=0; int64_t g = aryabhata_kuttaka_gcd(35, 15, x, y);
  if (g == 5 && (35*x + 15*y) == 5 && mod_inv_kuttaka(7, 26) == 15) ++pass;

  BeamSearch4 bm; for (u32 i=1;i<=6;++i) bm.push(i, float(i));
  if (bm.cnt == 4u && bm.best_id() == 6u && panini_apavada_select(1u, 2u, true) == 2u &&
      backtrack_budget_ok(3u, 5u, 10u, 100u)) ++pass;

  const u32 ans[5]={42, 7, 42, 42, 9}; auto vr = self_consistency_vote(ans, 5u);
  if (vr.winner == 42u && vr.agree_pm == 600u) ++pass;

  ConstraintMask16 cm; cm.allow_only(0b0101u); cm.forbid(0u);
  if (pramana_step_valid(false, true, 0u) && !pramana_step_valid(false, true, 2u) &&
      !cm.is_allowed(0u) && cm.is_allowed(2u) && cm.count() == 1u) ++pass;

  GoalDecomp8 gd; gd.add_goal(); gd.add_goal(); gd.mark_done(0u);
  if (gd.progress_pm() == 500u && !gd.all_done() &&
      select_think_mode(0.8f, 500u) == ThinkMode::SYSTEM2_TOT &&
      select_think_mode(0.8f, 100u) == ThinkMode::SYSTEM1_FAST) ++pass;

  if (chakravala_pell_ok(649, 180, 13, 1) && is_causal_premise(true, false) &&
      tot_should_prune(0.4f, 0.7f)) ++pass;

  ReasonTraceHdr hdr; hdr.steps=8u;
  if (calibrate_conf(0.9f, 0.5f) < 0.9f && sizeof(ReasonTraceHdr) == 16u && hdr.valid()) ++pass;

  if (reason_a_self_check()) ++pass;

  std::printf("Phase 043 (D15-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
