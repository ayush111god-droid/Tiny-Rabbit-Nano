#pragma once
#include <cstdint>
#include "d16_proc_a2.hpp"
#include "d16_proc_b2.hpp"
namespace tr::d16 {
// D16P41-P43: Delta patch, skill fingerprint & shadow A/B winner
struct ProcDeltaPatch { u16 new_steps, new_version; u8 set_pinned; };
inline void apply_skill_delta(ProcSkill& s, const ProcDeltaPatch& p) {
  s.step_count = p.new_steps; s.version = p.new_version;
  if (p.set_pinned) s.pinned = 1u;
}
inline u32 proc_skill_fingerprint(u32 trigger_hash, u16 steps, u16 ver, u32 cap_mask) {
  u32 h = 2166136261u ^ trigger_hash; h *= 16777619u;
  h ^= (u32(steps) << 16) | u32(ver); h *= 16777619u;
  h ^= cap_mask; return h * 16777619u;
}
inline u8 proc_shadow_ab_winner(u32 a_wins, u32 a_runs, u32 b_wins, u32 b_runs) {
  if (a_runs < 5u || b_runs < 5u) return 0u;
  float ra = float(a_wins) / float(a_runs), rb = float(b_wins) / float(b_runs);
  if (rb >= ra + 0.05f) return 2u;
  if (ra >= rb + 0.05f) return 1u;
  return 0u;
}
// D16P44-P46: Skill RAM/slot budget, ESP32 offload gate & Ghanapatha dual-hash verify
struct SkillBudgetPool {
  u32 max_ram_bytes=65536, used_ram_bytes=0; u8 max_active=16, active=0;
  bool can_admit(u32 bytes) const {
    return active < max_active && (used_ram_bytes + bytes) <= max_ram_bytes;
  }
};
inline bool proc_esp32_offload_eligible(u16 steps, u32 ram_bytes, bool needs_net) {
  return steps > 0u && steps <= 8u && ram_bytes <= 16384u && !needs_net;
}
inline bool proc_ghanapatha_verify(u32 fwd, u32 rev, u32 exp_fwd, u32 exp_rev) {
  return fwd == exp_fwd && rev == exp_rev;
}
// D16P47-P50: Failure classifier, circuit breaker, Darwin-Godel gate & rank score
inline u8 proc_failure_class(u8 err_code) {
  if (err_code == 0u) return 0u;
  if (err_code < 10u) return 1u;
  if (err_code < 20u) return 2u;
  return 3u;
}
inline bool proc_circuit_breaker(u8 consec_fails, u8 thresh=3u) { return consec_fails >= thresh; }
inline bool proc_darwin_godel_eligible(float cand_sr, float base_sr, bool sandbox_ok, bool vajra_ok) {
  return sandbox_ok && vajra_ok && cand_sr >= (base_sr + 0.03f);
}
inline float proc_skill_rank_score(float sr, float utility, bool habit) {
  return 0.6f * sr + 0.4f * utility + (habit ? 0.1f : 0.f);
}
} // namespace tr::d16
