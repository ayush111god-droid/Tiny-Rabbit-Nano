#pragma once
#include <cstdint>
#include "d21_plan_c1.hpp"
namespace tr::d21 {
// D21P51-P53: Swarm health report, checkpoint integrity & least-privilege capability guard
struct SwarmHealth { u8 active_agents=0, failed_tasks=0; u16 completion_pm=0; u8 kill_switch=0; };
inline bool swarm_health_ok(const SwarmHealth& h) {
  return !h.kill_switch && h.failed_tasks == 0u && h.active_agents > 0u;
}
inline bool plan_checkpoint_restore_ok(u32 saved_h, u32 loaded_h) {
  return saved_h != 0u && saved_h == loaded_h;
}
inline bool agent_permission_scoped(u32 req_perms, u32 granted_perms) {
  return (granted_perms & req_perms) == req_perms;
}
// D21P54-P56: Escalation summary trigger, deterministic replay & final commit gate
inline bool plan_escalation_summary_needed(u8 retries, u8 risk) { return retries >= 2u || risk >= 2u; }
inline bool plan_deterministic_replay_ok(u32 h1, u32 h2) { return h1 != 0u && h1 == h2; }
inline bool plan_final_commit_gate(bool dryrun_ok, bool perms_ok, bool kill_clear) {
  return dryrun_ok && perms_ok && kill_clear;
}
// D21P57-P60: "TRAL" lock header, validator & Domain 21 full 60/60 lock
struct PlanLockHeader { u32 magic, ver, parts_locked, checksum; };
inline PlanLockHeader make_plan_lock_header(u32 parts, u32 audit_hash) {
  return PlanLockHeader{0x4C415254u, 1u, parts, audit_hash ^ (parts * 2654435761u)};
}
inline bool plan_lock_header_valid(const PlanLockHeader& h, u32 audit_hash) {
  return h.magic == 0x4C415254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (audit_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain21_full_lock() {
  PlanAuditRing8 log;
  log.record({1u, 101u, 0u, 0u, 100u}); log.record({1u, 101u, 1u, 0u, 250u});
  u32 ah = plan_audit_checksum(log);
  PlanLockHeader hdr = make_plan_lock_header(60u, ah);
  SwarmHealth sh{2u, 0u, 1000u, 0u};
  return plan_a_self_check() && plan_b_self_check() && swarm_health_ok(sh) &&
         !agent_kill_switch_active(false, false, false) &&
         plan_final_commit_gate(true, true, true) && plan_lock_header_valid(hdr, ah);
}
} // namespace tr::d21
