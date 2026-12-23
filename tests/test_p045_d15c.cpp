#include <cstdio>
#include <cmath>
#include "d15_reason_c2.hpp"
using namespace tr::d15;

int main() {
  int pass = 0;
  i64 x=0, y=0;
  i64 g = kuttaka_egcd(240, 46, x, y);
  if (g == 2 && (240*x + 46*y) == 2) ++pass;

  i64 r=0, m=0;
  if (kuttaka_crt2(2, 3, 3, 5, r, m) && r == 8 && m == 15) ++pass;

  i64 xr=0, yr=0;
  brahmagupta_compose(3, 2, 3, 2, 2, xr, yr);
  if (chakravala_pell_ok(3, 2, 2) && chakravala_pell_ok(xr, yr, 2) && xr == 17 && yr == 12) ++pass;

  if (std::fabs(madhava_pi_approx(50u) - 3.14159265) < 1e-4) ++pass;

  const HornRule rules[2] = {{0b0011u, 0b0100u}, {0b0100u, 0b1000u}};
  if (horn_forward_chain(0b0011u, rules, 2u) == 0b1111u &&
      clause3_sat(0b010u, 0b001u, 0b100u) && !clause3_sat(0b100u, 0b001u, 0b100u)) ++pass;

  u16 dom_a = 0b0111u;
  if (csp_prune_neq(dom_a, 0b0010u) && dom_a == 0b0101u &&
      astar_f_score(5u, 7u) == 12u && heuristic_consistent(7u, 4u, 3u)) ++pass;

  if (ucb1_score(0.f, 0u, 10u) > 1e8f &&
      ucb1_score(4.f, 5u, 20u) > ucb1_score(2.f, 5u, 20u) &&
      tarka_refutes(true, true) && !tarka_refutes(false, true)) ++pass;

  ProofTrace8 pt;
  pt.push(10u, 0x1111u, true); pt.push(20u, 0x2222u, true);
  u32 h1 = proof_chain_hash(pt);
  ProofTrace8 pt2 = pt; pt2.steps[1].state_hash = 0x2223u;
  if (pt.all_verified() && h1 != proof_chain_hash(pt2)) ++pass;

  const float pr[2] = {0.9f, 0.1f}; const u8 oc[2] = {1u, 0u};
  const float cand[3] = {0.6f, 0.92f, 0.81f};
  if (brier_score_mean(pr, oc, 2u) < 0.02f && select_best_candidate(cand, 3u) == 1u &&
      symbolic_override_gate(true, 0.1f) && !symbolic_override_gate(false, 0.5f) &&
      should_abstain(0.8f, true, 2u) && !should_abstain(0.8f, false, 2u)) ++pass;

  if (domain15_full_lock()) ++pass;

  std::printf("Phase 045 (D15-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
