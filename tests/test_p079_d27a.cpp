#include <cstdio>
#include <cmath>
#include "d27_eval_a2.hpp"
using namespace tr::d27;

int main() {
  int pass = 0;
  const float p[2] = {0.9f, 0.2f}; const u8 y[2] = {1u, 0u};
  if (std::fabs(brier_score_batch(p, y, 2u) - 0.025f) < 1e-4f) ++pass;

  if (binary_nll(0.9f, 1u) < 0.15f && binary_nll(0.1f, 1u) > 2.0f) ++pass;

  if (should_abstain(0.75f, 0.15f, 0.65f) && !should_abstain(0.85f, 0.15f, 0.65f)) ++pass;

  if (std::fabs(hallucination_risk_score(0.4f, 0.2f, 0.0f) - 0.27f) < 1e-4f) ++pass;

  if (syadvada_epistemic_tier(0.95f, true) == 0u &&
      syadvada_epistemic_tier(0.90f, false) == 3u &&
      syadvada_epistemic_tier(0.40f, false) == 1u) ++pass;

  if (citation_grounding_pm(9u, 10u) == 900u) ++pass;

  CritiqueRubric8 r;
  r.add({1u, 3u, 8u, 1u}); r.add({2u, 1u, 10u, 0u});
  if (r.weighted_score_pm() == 850u && r.all_mandatory_passed(8u) && !r.all_mandatory_passed(9u)) ++pass;

  if (std::fabs(self_consistency_agreement(4u, 5u) - 0.8f) < 1e-4f &&
      std::fabs(overconfidence_gap(0.90f, 0.75f) - 0.15f) < 1e-4f) ++pass;

  if (pramana_evidence_grade(true, true, true) == 3u &&
      pramana_evidence_grade(true, false, true) == 2u &&
      pramana_evidence_grade(true, true, false) == 0u) ++pass;

  if (eval_a_self_check()) ++pass;

  std::printf("Phase 079 (D27-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
