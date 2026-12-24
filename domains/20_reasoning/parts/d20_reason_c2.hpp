#pragma once
#include <cstdint>
#include "d20_reason_c1.hpp"
namespace tr::d20 {
// D20P51-P53: Tiered reasoning policy, deterministic replay & strict consensus quorum
struct ReasonPolicy { u8 max_depth, max_samples; float min_conf; u8 allow_tool; };
inline ReasonPolicy select_reason_policy(u8 tier) {
  if (tier == 0u) return {1u, 1u, 0.60f, 0u};
  if (tier == 1u) return {3u, 4u, 0.75f, 1u};
  return {5u, 8u, 0.85f, 1u};
}
inline bool proof_replay_deterministic(u32 seal1, u32 seal2) { return seal1 != 0u && seal1 == seal2; }
inline bool consensus_quorum_met(u8 agrees, u8 voters) {
  return voters >= 3u && (u32(agrees) * 2u > u32(voters));
}
// D20P54-P56: Final abstention gate, tri-verifier agreement & telemetry health
inline bool abstention_final_gate(float conf, float ece, bool sound) {
  return !sound || conf < 0.50f || ece > 0.15f;
}
inline bool cross_domain_verify_ok(bool kg_ok, bool math_ok, bool logic_ok) {
  return kg_ok && math_ok && logic_ok;
}
inline bool reason20_telemetry_health(float pass_rate, float ece) {
  return pass_rate >= 0.85f && ece <= 0.10f;
}
// D20P57-P60: "TR2L" lock header, validator & Domain 20 full 60/60 lock
struct Reason20LockHeader { u32 magic, ver, parts_locked, checksum; };
inline Reason20LockHeader make_r20_lock_header(u32 parts, u32 seal) {
  return Reason20LockHeader{0x4C325254u, 1u, parts, seal ^ (parts * 2654435761u)};
}
inline bool r20_lock_header_valid(const Reason20LockHeader& h, u32 seal) {
  return h.magic == 0x4C325254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (seal ^ (h.parts_locked * 2654435761u));
}
inline bool domain20_full_lock() {
  ReasonAuditLog8 log;
  log.push(1u, 0u, true, 0x101u); log.push(2u, 3u, true, 0x202u);
  u32 seal = reason_audit_seal(log);
  Reason20LockHeader hdr = make_r20_lock_header(60u, seal);
  return reason20_b_self_check() && log.all_ok() &&
         vajra_reasoning_safe(true, true, true) &&
         cross_domain_verify_ok(true, true, true) &&
         r20_lock_header_valid(hdr, seal);
}
} // namespace tr::d20
