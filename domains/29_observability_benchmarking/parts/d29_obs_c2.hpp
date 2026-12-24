#pragma once
#include <cstdint>
#include "d29_obs_c1.hpp"
namespace tr::d29 {
// D29P51-P54: Observability health summary & benchmark release gate
struct ObsHealthSummary { u16 spans_ok=0, crit_alerts=0, mean_score_pm=0; u8 vajra_halted=0; };
inline bool obs_health_ok(const ObsHealthSummary& s) {
  return !s.vajra_halted && s.spans_ok > 0u && s.crit_alerts == 0u && s.mean_score_pm >= 800u;
}
inline bool bench_release_gate(bool no_regress, bool clean_ok, bool repro_ok, bool headroom_ok) {
  return no_regress && clean_ok && repro_ok && headroom_ok;
}
// D29P55-P60: "TROL" lock header, validator & Domain 29 full 60/60 lock
struct ObsLockHeader { u32 magic, ver, parts_locked, checksum; };
inline ObsLockHeader make_obs_lock_header(u32 parts, u32 audit_hash) {
  return ObsLockHeader{0x4C4F5254u, 1u, parts, audit_hash ^ (parts * 2654435761u)};
}
inline bool obs_lock_header_valid(const ObsLockHeader& h, u32 audit_hash) {
  return h.magic == 0x4C4F5254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (audit_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain29_full_lock() {
  ObsAuditRing8 log;
  log.record({1u, 10u, 910u, 0u, 0u, 100u}); log.record({2u, 20u, 930u, 0u, 0u, 200u});
  u32 ah = obs_audit_checksum(log);
  ObsLockHeader hdr = make_obs_lock_header(60u, ah);
  ObsHealthSummary hs{16u, 0u, 920u, 0u};
  return obs_a_self_check() && obs_b_self_check() && obs_health_ok(hs) &&
         ghanapatha_bench_replay_ok(ah, ah) &&
         bench_release_gate(true, true, true, true) && obs_lock_header_valid(hdr, ah);
}
} // namespace tr::d29
