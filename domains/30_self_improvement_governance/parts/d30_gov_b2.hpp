#pragma once
#include <cstdint>
#include "d30_gov_b1.hpp"
namespace tr::d30 {
// D30P31-P33: 8-slot versioned evolution lineage table (rollback chain)
struct LineageNode { u32 ver_id=0, parent_ver=0, state_hash=0; u8 active=0, locked=0; };
struct LineageTable8 {
  LineageNode n[8]{}; u8 count=0;
  bool add(const LineageNode& x) { if (count >= 8u || x.ver_id == 0u) return false; n[count++] = x; return true; }
  u32 active_version() const {
    for (u8 i = count; i > 0u; --i) if (n[i - 1u].active) return n[i - 1u].ver_id;
    return 0u;
  }
  u32 rollback_target(u32 cur_ver) const {
    for (u8 i = 0u; i < count; ++i) if (n[i].ver_id == cur_ver) return n[i].parent_ver;
    return 0u;
  }
};
// D30P34-P38: Dual-key promotion, drift ceiling & shadow diff equivalence
inline bool dual_key_promote_ok(bool darwin_pass, bool owner_signed, bool vajra_clear) {
  return darwin_pass && owner_signed && vajra_clear;
}
inline bool drift_ceiling_ok(float kl_drift, float max_kl) { return kl_drift <= max_kl; }
inline bool shadow_output_match_pm(u16 match_pm, u16 min_pm) { return match_pm >= min_pm; }
// D30P39-P40: D30-B self-check
inline bool gov_b_self_check() {
  SandboxTrial t{1u, 0.85f, 0.90f, 1u, 1u, 1u};
  GovVote v{3u, 0u, 3u, 0u};
  return darwin_godel_trial_passed(t, 0.02f) && gov_quorum_approved(v) &&
         canary_next_traffic_pm(50u, true) == 250u && canary_next_traffic_pm(50u, false) == 0u;
}
} // namespace tr::d30
