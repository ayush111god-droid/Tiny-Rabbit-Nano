#include <cstdio>
#include <cmath>
#include "d30_gov_a2.hpp"
using namespace tr::d30;
int main() {
  int pass = 0;
  ProposalQueue8 pq;
  pq.enqueue({1u, 1801u, 20u, 1u, 0u, 2u, 0x11u});
  pq.enqueue({2u, 1802u, 28u, 3u, 1u, 3u, 0x22u});
  if (pq.count == 2u && pq.high_risk_count() == 1u) ++pass;
  if (expansion_part_id_valid(1801u) && !expansion_part_id_valid(1800u)) ++pass;
  if (!touches_immutable_core(false, false, false) && touches_immutable_core(true, false, false)) ++pass;
  if (proposal_risk_tier(false, false, false) == 0u && proposal_risk_tier(false, false, true) == 3u) ++pass;
  if (pramana_proposal_evidence_ok(2u, 1u) && !pramana_proposal_evidence_ok(1u, 1u)) ++pass;
  if (proposal_fingerprint(1801u, 0xAAu) != proposal_fingerprint(1802u, 0xAAu) && rollback_plan_required(1u)) ++pass;
  ChangeWindow open{100u, 500u, 0u}, frozen{100u, 500u, 1u};
  if (change_window_open(open, 200u) && !change_window_open(frozen, 200u)) ++pass;
  if (owner_approval_required(2u, false, false) && !owner_approval_required(1u, false, false)) ++pass;
  if (std::fabs(proposal_priority_score(10.f, 2.f, 4.f) - 2.f) < 1e-4f && self_mod_depth_ok(2u, 3u)) ++pass;
  if (gov_a_self_check()) ++pass;
  std::printf("Phase 088 (D30-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
