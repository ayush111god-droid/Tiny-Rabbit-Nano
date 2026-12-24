#pragma once
#include <cstdint>
#include "d29_obs_a2.hpp"
#include "d29_obs_b2.hpp"
namespace tr::d29 {
// D29P41-P42: 8-event observability audit ring & FNV-1a chain digest
struct ObsAuditEntry { u32 run_id=0; u16 bench_id=0, score_pm=0; u8 status=0, pad=0; u32 ts_ms=0; };
struct ObsAuditRing8 {
  ObsAuditEntry ev[8]{}; u8 count=0;
  bool record(const ObsAuditEntry& e) { if (count >= 8u) return false; ev[count++] = e; return true; }
};
inline u32 obs_audit_checksum(const ObsAuditRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= log.ev[i].run_id ^ (u32(log.ev[i].bench_id) << 16); h *= 16777619u;
    h ^= u32(log.ev[i].score_pm) ^ (u32(log.ev[i].status) << 16) ^ log.ev[i].ts_ms; h *= 16777619u;
  }
  return h;
}
// D29P43-P47: Ghanapatha replay, Darwin-Godel bench gate, OTel integrity & refresh SLA
inline bool ghanapatha_bench_replay_ok(u32 fwd_hash, u32 rev_hash) {
  return fwd_hash != 0u && fwd_hash == rev_hash;
}
inline bool darwin_godel_bench_gate(float t_stat, bool no_regress, bool clean_data) {
  return no_regress && clean_data && t_stat >= 2.0f;
}
inline bool otel_span_integrity_ok(u32 trace_id, u32 span_id, u32 dur_us) {
  return trace_id != 0u && span_id != 0u && dur_us > 0u;
}
// D29P48-P50: Dashboard refresh SLA & storage retention cap
inline bool dashboard_refresh_sla_ok(u32 lag_ms, u32 max_lag_ms) { return lag_ms <= max_lag_ms; }
inline bool telemetry_retention_ok(u32 used_mb, u32 cap_mb) { return used_mb <= cap_mb; }
} // namespace tr::d29
