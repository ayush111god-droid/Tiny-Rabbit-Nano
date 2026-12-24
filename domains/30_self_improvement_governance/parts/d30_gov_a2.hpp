#pragma once
#include <cstdint>
#include "d30_gov_a1.hpp"
namespace tr::d30 {
// D30P11-P14: Kalachakra change window & owner approval policy
struct ChangeWindow { u32 start_ms=0, end_ms=0; u8 frozen=0; };
inline bool change_window_open(const ChangeWindow& w, u32 now_ms) {
  return !w.frozen && now_ms >= w.start_ms && now_ms < w.end_ms;
}
inline bool owner_approval_required(u8 risk_tier, bool expands_perms, bool touches_core) {
  return risk_tier >= 2u || expands_perms || touches_core;
}
// D30P15-P18: Priority scoring, recursion depth cap & cooldown guard
inline float proposal_priority_score(float expected_gain, float risk_penalty, float cost) {
  return (expected_gain - risk_penalty) / (cost > 1e-3f ? cost : 1.f);
}
inline bool self_mod_depth_ok(u8 depth, u8 max_depth) { return depth <= max_depth; }
inline bool evolution_cooldown_ok(u32 last_ms, u32 now_ms, u32 cooldown_ms) {
  return now_ms >= last_ms && (now_ms - last_ms) >= cooldown_ms;
}
// D30P19-P20: D30-A self-check
inline bool gov_a_self_check() {
  EvolutionProposal p{1u, 1801u, 30u, 1u, 0u, 2u, 0xABCDu};
  ChangeWindow cw{0u, 10000u, 0u};
  return proposal_valid(p) && expansion_part_id_valid(p.target_part) &&
         !touches_immutable_core(false, false, false) &&
         pramana_proposal_evidence_ok(p.evidence_tier, p.risk_tier) &&
         change_window_open(cw, 500u);
}
} // namespace tr::d30
