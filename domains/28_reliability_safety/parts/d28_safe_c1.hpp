#pragma once
#include <cstdint>
#include "d28_safe_a2.hpp"
#include "d28_safe_b2.hpp"
namespace tr::d28 {
// D28P41-P42: 8-event VAJRA safety audit ring & FNV-1a chain digest
struct SafetyAuditEvent { u32 ev_id=0; u16 rule_id=0; u8 esc=0, blocked=0; u32 ts_ms=0; };
struct SafetyAuditRing8 {
  SafetyAuditEvent ev[8]{}; u8 count=0;
  bool record(const SafetyAuditEvent& e) { if (count >= 8u) return false; ev[count++] = e; return true; }
};
inline u32 safety_audit_checksum(const SafetyAuditRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= log.ev[i].ev_id ^ (u32(log.ev[i].rule_id) << 16); h *= 16777619u;
    h ^= u32(log.ev[i].esc) ^ (u32(log.ev[i].blocked) << 8) ^ log.ev[i].ts_ms; h *= 16777619u;
  }
  return h;
}
// D28P43-P47: VAJRA hardware invariant, Ghanapatha failover & Darwin-Godel safety veto
inline bool vajra_invariant_preserved(bool kill_wired, bool spi_guarded, bool radio_iso) {
  return kill_wired && spi_guarded && radio_iso;
}
inline bool ghanapatha_failover_roundtrip_ok(u32 pre_h, u32 post_h) {
  return pre_h != 0u && pre_h == post_h;
}
inline bool darwin_godel_safety_veto(bool lowers_safety, bool touches_vajra) {
  return lowers_safety || touches_vajra;
}
// D28P48-P50: Postmortem trigger & recovery SLA check
inline bool incident_postmortem_required(u8 sev, bool user_impact) { return sev >= 2u || user_impact; }
inline bool recovery_sla_met(u32 actual_ms, u32 max_ms) { return actual_ms <= max_ms; }
} // namespace tr::d28
