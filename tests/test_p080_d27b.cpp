#include <cstdio>
#include <cmath>
#include "d27_eval_b2.hpp"
using namespace tr::d27;

int main() {
  int pass = 0;
  if (std::fabs(temp_calibrated_prob(0.f, 2.f) - 0.5f) < 1e-5f &&
      temp_calibrated_prob(2.f, 2.f) < temp_calibrated_prob(2.f, 1.f)) ++pass;

  CalibBin4 cb{};
  calib_bin_add(cb, 0.8f, 1u); calib_bin_add(cb, 0.8f, 1u); calib_bin_add(cb, 0.2f, 0u);
  if (calib_ece_4(cb) < 0.21f) ++pass;

  if (self_refine_should_stop(0.80f, 0.805f, 0.01f, 1u, 3u) &&
      !self_refine_should_stop(0.80f, 0.85f, 0.01f, 1u, 3u) &&
      self_refine_should_stop(0.80f, 0.90f, 0.01f, 3u, 3u)) ++pass;

  if (std::fabs(elo_rating_delta(1500.f, 1500.f, 1.f, 32.f) - 16.f) < 1e-4f) ++pass;

  if (std::fabs(f1_score_counts(8u, 2u, 2u) - 0.8f) < 1e-4f &&
      hetvabhasa_self_clean(0u) && !hetvabhasa_self_clean(0b10u)) ++pass;

  SelfErrorRing8 er;
  er.log({101u, 24u, 2u, 1u, 100u}); er.log({102u, 25u, 3u, 0u, 200u});
  if (er.count == 2u && er.unrecovered_count() == 1u) ++pass;

  // pass@1 with n=5, c=2 is 0.4; pass@2 is 1 - (3/5)*(2/4) = 0.7
  if (std::fabs(pass_at_k_est(5u, 2u, 1u) - 0.4f) < 1e-4f &&
      std::fabs(pass_at_k_est(5u, 2u, 2u) - 0.7f) < 1e-4f) ++pass;

  if (hallucination_budget_ok(0.02f, 0.05f) && !hallucination_budget_ok(0.08f, 0.05f)) ++pass;

  if (reflection_depth_ok(2u, 3u) && confidence_monotonic_ok(0.92f, 0.65f)) ++pass;

  if (eval_b_self_check()) ++pass;

  std::printf("Phase 080 (D27-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
