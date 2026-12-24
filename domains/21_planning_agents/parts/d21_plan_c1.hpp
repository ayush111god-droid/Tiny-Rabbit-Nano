#pragma once
#include <cstdint>
#include "d21_plan_a2.hpp"
#include "d21_plan_b2.hpp"
namespace tr::d21 {
// D21P41-P42: 8-event multi-agent execution audit ring & FNV-1a chain digest
struct PlanAuditEvent { u16 task_id=0, agent_id=0; u8 kind=0, risk=0; u32 ts_ms=0; };
struct PlanAuditRing8 {
  PlanAuditEvent ev[8]{}; u8 count=0;
  bool record(const PlanAuditEvent& e) { if (count >= 8u) return false; ev[count++] = e; return true; }
};
inline u32 plan_audit_checksum(const PlanAuditRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= (u32(log.ev[i].task_id) << 16) | u32(log.ev[i].agent_id); h *= 16777619u;
    h ^= u32(log.ev[i].kind) ^ (u32(log.ev[i].risk) << 8) ^ log.ev[i].ts_ms; h *= 16777619u;
  }
  return h;
}
// D21P43-P46: GPIO4/VAJRA kill switch, makespan speedup, ESP32 delegate & Ghanapatha verify
inline bool agent_kill_switch_active(bool gpio4_stop, bool vajra_halt, bool user_cancel) {
  return gpio4_stop || vajra_halt || user_cancel;
}
inline float plan_makespan_speedup(u32 seq_ms, u32 par_ms) {
  return par_ms ? (float(seq_ms) / float(par_ms)) : 0.f;
}
inline bool plan_esp32_delegate_ok(u8 role, u32 ram_bytes, bool offline_ok) {
  return role == 4u && ram_bytes <= 32768u && offline_ok;
}
inline bool ghanapatha_plan_verify(u32 fwd_goal, u32 rev_init, u32 orig_init) {
  return fwd_goal != 0u && rev_init == orig_init;
}
// D21P47-P50: Multi-agent credit, dry-run gate, Darwin-Godel planner upgrade & SLA compliance
inline float agent_reward_credit(float total_r, u16 agent_steps, u16 total_steps) {
  return total_steps ? (total_r * float(agent_steps) / float(total_steps)) : 0.f;
}
inline bool plan_sandbox_dryrun_ok(bool no_destr, bool budget_ok, bool cycle_free) {
  return no_destr && budget_ok && cycle_free;
}
inline bool darwin_godel_planner_upgrade(float c_sr, float b_sr, float c_ms, float b_ms) {
  if (c_sr >= b_sr + 0.02f) return true;
  return c_sr >= b_sr && b_ms > 1e-3f && c_ms <= (b_ms * 0.85f);
}
inline u16 plan_sla_compliance_pm(u32 on_time, u32 total) {
  return total ? u16((u64(on_time) * 1000ull) / u64(total)) : 1000u;
}
} // namespace tr::d21
