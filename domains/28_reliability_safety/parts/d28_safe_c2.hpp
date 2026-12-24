#pragma once
#include <cstdint>
#include "d28_safe_c1.hpp"
namespace tr::d28 {
// D28P51-P54: Safety health summary & final VAJRA release signoff
struct SafetyHealthSummary { u16 checks_ok=0, crit_faults=0, uptime_pm=0; u8 vajra_halted=0; };
inline bool safety_health_ok(const SafetyHealthSummary& s) {
  return !s.vajra_halted && s.checks_ok > 0u && s.crit_faults == 0u && s.uptime_pm >= 990u;
}
inline bool safe_release_signoff(bool vajra_ok, bool tmr_ok, bool wal_ok, bool no_veto) {
  return vajra_ok && tmr_ok && wal_ok && no_veto;
}
// D28P55-P60: "TRVL" VAJRA lock header, validator & Domain 28 full 60/60 lock
struct SafeLockHeader { u32 magic, ver, parts_locked, checksum; };
inline SafeLockHeader make_safe_lock_header(u32 parts, u32 audit_hash) {
  return SafeLockHeader{0x4C565254u, 1u, parts, audit_hash ^ (parts * 2654435761u)};
}
inline bool safe_lock_header_valid(const SafeLockHeader& h, u32 audit_hash) {
  return h.magic == 0x4C565254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (audit_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain28_full_lock() {
  SafetyAuditRing8 log;
  log.record({1u, 10u, 0u, 0u, 100u}); log.record({2u, 20u, 1u, 1u, 200u});
  u32 ah = safety_audit_checksum(log);
  SafeLockHeader hdr = make_safe_lock_header(60u, ah);
  SafetyHealthSummary hs{12u, 0u, 999u, 0u};
  return safe_a_self_check() && safe_b_self_check() && safety_health_ok(hs) &&
         vajra_invariant_preserved(true, true, true) &&
         !darwin_godel_safety_veto(false, false) &&
         safe_release_signoff(true, true, true, true) && safe_lock_header_valid(hdr, ah);
}
} // namespace tr::d28
