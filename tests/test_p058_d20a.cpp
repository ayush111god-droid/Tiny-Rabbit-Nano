#include <cstdio>
#include <cmath>
#include "d20_reason_a2.hpp"
using namespace tr::d20;

int main() {
  int pass = 0;
  ThoughtTree16 tt;
  int r = tt.add_root(10u, 0.5f);
  tt.expand(u16(r), 20u, 0.9f);
  tt.expand(u16(r), 30u, 0.2f);
  if (tt.best_open_idx() == 1 && tt.prune_below(0.4f) == 1u && tt.n[2].status == 2u) ++pass;

  const float sc[2] = {0.81f, 1.0f};
  if (cot_step_confidence(0.8f, true) > cot_step_confidence(0.8f, false) &&
      std::fabs(prm_geom_mean(sc, 2u) - 0.9f) < 1e-3f) ++pass;

  const u32 ans[4] = {42u, 7u, 42u, 42u}; const float w[4] = {0.9f, 0.5f, 0.8f, 0.8f};
  u32 best = 0u; float frac = self_consistency_weighted_vote(ans, w, 4u, best);
  if (best == 42u && frac > 0.8f && tot_beam_keep(0.8f, 0.5f, 2u, 4u)) ++pass;

  if (panchavayava_valid(true,true,true,true,true) && !panchavayava_valid(true,false,true,true,true) &&
      hetvabhasa_flags(true,false,false) == 1u && syadvada_mode_valid(7u) && !syadvada_mode_valid(0u)) ++pass;

  if (reasoning_depth_budget(5u, 500u) == 5u && reasoning_depth_budget(5u, 50u) == 1u) ++pass;

  if (debate_winner({0.8f, 0.7f, 2u, 1u}) == 1u && debate_winner({0.5f, 0.8f, 1u, 2u}) == 2u &&
      backtrack_needed(0.4f, 0.9f, 0u) && !backtrack_needed(0.8f, 0.9f, 1u)) ++pass;

  if (decomposition_gain(100u, 60u, 15u) && !decomposition_gain(100u, 80u, 25u) &&
      modus_ponens(true, true) && modus_tollens_not_p(true, true)) ++pass;

  const float pr[2]={0.5f, 0.5f}, lk[2]={0.8f, 0.8f}, cp[2]={3.f, 1.f};
  if (abductive_best_idx(pr, lk, cp, 2u) == 1 && counterexample_refutes(true, 1u) &&
      !counterexample_refutes(true, 0u)) ++pass;

  if (analogical_transfer_conf(0.8f, 0.2f) > analogical_transfer_conf(0.8f, 0.8f) &&
      cot_early_exit(0.9f, 3u, 4u) && !cot_early_exit(0.7f, 3u, 4u)) ++pass;

  if (reason20_a_self_check()) ++pass;

  std::printf("Phase 058 (D20-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
