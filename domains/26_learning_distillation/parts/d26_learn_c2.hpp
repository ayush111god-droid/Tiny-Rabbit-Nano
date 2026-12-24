#pragma once
#include <cstdint>
#include "d26_learn_c1.hpp"
namespace tr::d26 {
// D26P51-P54: Learning health summary, rollback trigger & student deploy gate
struct LearnHealthSummary { u16 epochs_done=0, nan_steps=0; u32 sd_used_mb=0; u8 vajra_halted=0; };
inline bool learn_health_ok(const LearnHealthSummary& s) {
  return !s.vajra_halted && s.epochs_done > 0u && s.nan_steps == 0u && s.sd_used_mb <= GLUTTONY_SD_CAP_MB;
}
inline bool distill_rollback_needed(u16 nan_steps, float loss_now, float loss_cap) {
  return nan_steps > 0u || loss_now > loss_cap;
}
inline bool student_deploy_gate(bool fidelity_ok, bool compress_ok, bool thermal_ok, bool vajra_ok) {
  return fidelity_ok && compress_ok && thermal_ok && vajra_ok;
}
// D26P55-P60: "TRDL" lock header, validator & Domain 26 full 60/60 lock
struct LearnLockHeader { u32 magic, ver, parts_locked, checksum; };
inline LearnLockHeader make_learn_lock_header(u32 parts, u32 audit_hash) {
  return LearnLockHeader{0x4C445254u, 1u, parts, audit_hash ^ (parts * 2654435761u)};
}
inline bool learn_lock_header_valid(const LearnLockHeader& h, u32 audit_hash) {
  return h.magic == 0x4C445254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (audit_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain26_full_lock() {
  DistillAuditRing8 log;
  log.record({100u, 1u, 1u, 180u, 1000u}); log.record({200u, 2u, 1u, 140u, 2000u});
  u32 ah = distill_audit_checksum(log);
  LearnLockHeader hdr = make_learn_lock_header(60u, ah);
  LearnHealthSummary hs{3u, 0u, 4096u, 0u};
  return learn_a_self_check() && learn_b_self_check() && learn_health_ok(hs) &&
         gluttony_campaign_stage_ok(0u, 5u, false) &&
         student_deploy_gate(true, true, true, true) && learn_lock_header_valid(hdr, ah);
}
} // namespace tr::d26
