#include <cstdio>
#include <cmath>
#include "d15_reason_b2.hpp"
using namespace tr::d15;

int main() {
  int pass = 0;
  const float sc[3]={0.95f, 0.4f, 0.9f};
  if (std::fabs(prm_min_score(sc, 3u) - 0.4f) < 1e-4f &&
      std::fabs(bayes_posterior(0.5f, 0.8f, 0.2f) - 0.8f) < 1e-4f) ++pass;

  if (std::fabs(sulba_sqrt2_rational() - std::sqrt(2.f)) < 3e-6f &&
      sulba_pythagorean_ok(5, 12, 13) && !sulba_pythagorean_ok(5, 12, 14)) ++pass;

  ReflexionLoop rl;
  bool r1 = rl.should_retry(0.5f, 0.85f), r2 = rl.should_retry(0.9f, 0.85f);
  if (ttc_sample_budget(0.9f, 1200u) == 16u && ttc_sample_budget(0.2f, 1200u) == 1u &&
      r1 && !r2 && rl.attempts == 1u) ++pass;

  const float unif[4]={0.25f,0.25f,0.25f,0.25f};
  if (implies_bool(false, false) && !implies_bool(true, false) &&
      std::fabs(analogy_score(true, 0.8f) - 0.9f) < 1e-4f &&
      std::fabs(entropy_bits_4(unif) - 2.f) < 1e-3f) ++pass;

  if (laghava_abductive_rank(0.5f, 0.8f, 1.f) > laghava_abductive_rank(0.5f, 0.8f, 3.f)) ++pass;

  u32 st = 0b0101u;
  if (strips_can_apply(st, 0b0100u) && strips_apply(st, 0b1000u, 0b0001u) == 0b1100u &&
      tool_call_worth_it(0.5f, 0.2f) && has_logical_contradiction(0b1010u, 0b0010u)) ++pass;

  if (pingala_comb_nk(5u, 2u) == 10ull && pingala_comb_nk(10u, 5u) == 252ull &&
      katapayadi_check_digit(1234u) == 0u) ++pass;

  ReasonBudgetGuard bg{500u, 0u, 4u, 0u};
  if (bg.consume(300u) && !bg.consume(300u) && bg.used_steps == 1u) ++pass;

  if (vote_early_stop(3u, 4u) && !vote_early_stop(2u, 4u) && should_step_back(2u) &&
      reason_accuracy_pm(19u, 20u) == 950u) ++pass;

  if (reason_b_self_check()) ++pass;

  std::printf("Phase 044 (D15-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
