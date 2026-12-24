#pragma once
#include <cstdint>
#include "d22_tool_c1.hpp"
namespace tr::d22 {
// D22P51-P54: Health summary, semver compat, confirmation rule & dry-run diff guard
struct ToolHealthSummary { u8 active_tools=0, open_circuits=0; u16 err_rate_pm=0; u8 vajra_halted=0; };
inline bool tool_health_ok(const ToolHealthSummary& s) {
  return !s.vajra_halted && s.active_tools > 0u && s.open_circuits == 0u && s.err_rate_pm <= 50u;
}
inline bool tool_version_compat(u16 maj, u16 req_maj, u16 min, u16 req_min) {
  return maj == req_maj && min >= req_min;
}
inline bool tool_confirmation_required(bool side_effect, u8 risk_tier) {
  return side_effect && risk_tier >= 2u;
}
inline bool tool_dryrun_diff_safe(u32 mutated, u32 max_mut, bool deletes_any) {
  return !deletes_any && mutated <= max_mut;
}
// D22P55-P60: Final dispatch gate, "TRTL" lock header & Domain 22 full 60/60 lock
inline bool tool_dispatch_commit_gate(bool schema_ok, bool vajra_ok, bool circuit_ok, bool budget_ok) {
  return schema_ok && vajra_ok && circuit_ok && budget_ok;
}
struct ToolLockHeader { u32 magic, ver, parts_locked, checksum; };
inline ToolLockHeader make_tool_lock_header(u32 parts, u32 audit_hash) {
  return ToolLockHeader{0x4C545254u, 1u, parts, audit_hash ^ (parts * 2654435761u)};
}
inline bool tool_lock_header_valid(const ToolLockHeader& h, u32 audit_hash) {
  return h.magic == 0x4C545254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (audit_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain22_full_lock() {
  ToolAuditRing8 log;
  log.record({1u, 10u, 0u, 0u, 50u}); log.record({2u, 20u, 0u, 1u, 120u});
  u32 ah = tool_audit_checksum(log);
  ToolLockHeader hdr = make_tool_lock_header(60u, ah);
  ToolHealthSummary hs{4u, 0u, 10u, 0u};
  return tool_a_self_check() && tool_b_self_check() && tool_health_ok(hs) &&
         tool_vajra_gate_ok(false, 1u, false) &&
         tool_dispatch_commit_gate(true, true, true, true) && tool_lock_header_valid(hdr, ah);
}
} // namespace tr::d22
