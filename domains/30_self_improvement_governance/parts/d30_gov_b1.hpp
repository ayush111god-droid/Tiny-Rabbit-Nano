#pragma once
#include <cstdint>
#include "d30_gov_a2.hpp"
namespace tr::d30 {
// D30P21-P24: Darwin-Godel sandbox trial, net utility & shadow canary traffic step
struct SandboxTrial {
  u32 prop_id=0; float base_score=0.f, cand_score=0.f;
  u8 tests_green=0, vajra_clean=0, zero_regress=0;
};
inline bool darwin_godel_trial_passed(const SandboxTrial& t, float min_gain) {
  return t.tests_green && t.vajra_clean && t.zero_regress &&
         (t.cand_score >= t.base_score + min_gain);
}
inline u16 canary_next_traffic_pm(u16 cur_pm, bool healthy) {
  if (!healthy) return 0u;
  if (cur_pm == 0u) return 50u;
  if (cur_pm < 250u) return 250u;
  if (cur_pm < 500u) return 500u;
  return 1000u;
}
// D30P25-P27: Governance quorum vote & owner veto supremacy
struct GovVote { u8 yes_votes=0, no_votes=0, total_voters=0, owner_veto=0; };
inline bool gov_quorum_approved(const GovVote& v) {
  if (v.owner_veto || v.total_voters == 0u) return false;
  return u16(v.yes_votes) * 2u > u16(v.total_voters) && v.no_votes == 0u;
}
// D30P28-P30: Auto-rollback trigger & evolution compute budget guard
inline bool canary_auto_rollback(u16 err_pm, u16 max_err_pm, u32 p95_ms, u32 max_p95_ms) {
  return err_pm > max_err_pm || p95_ms > max_p95_ms;
}
inline bool evo_compute_budget_ok(u32 spent_ms, u32 est_ms, u32 cap_ms) {
  return u64(spent_ms) + u64(est_ms) <= u64(cap_ms);
}
} // namespace tr::d30
