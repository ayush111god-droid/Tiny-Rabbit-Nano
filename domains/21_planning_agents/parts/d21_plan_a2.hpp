#pragma once
#include <cstdint>
#include "d21_plan_a1.hpp"
namespace tr::d21 {
// D21P11-P13: 8-subagent coordinator pool, replan trigger & parallel ready width
struct SubagentSlot { u16 agent_id=0, task_id=0; u8 role=0, busy=0; };
struct AgentPool8 {
  SubagentSlot s[8]{}; u8 n=0;
  bool register_agent(u16 id, u8 role) {
    if (n >= 8u) return false;
    s[n++] = {id, 0u, role, 0u}; return true;
  }
  int dispatch(u8 role, u16 task_id) {
    for (u8 i=0; i<n; ++i) if (!s[i].busy && s[i].role == role) {
      s[i].busy = 1u; s[i].task_id = task_id; return int(s[i].agent_id);
    }
    return -1;
  }
  bool release(u16 id) {
    for (u8 i=0; i<n; ++i) if (s[i].agent_id == id) { s[i].busy = 0u; s[i].task_id = 0u; return true; }
    return false;
  }
};
inline bool plan_replan_needed(u8 failed_tasks, float drift_score) {
  return failed_tasks > 0u || drift_score > 0.35f;
}
inline u8 plan_parallel_width(const TaskPlan16& p) {
  u8 w = 0u;
  for (u8 i=0; i<p.n; ++i)
    if (p.t[i].status == 0u && ((p.done_mask & p.t[i].dep_mask) == p.t[i].dep_mask)) ++w;
  return w;
}
// D21P14-P17: Chanakya escalation tier, velocity, slack & priority/risk conflict tie-break
inline u8 chanakya_escalation_tier(u8 attempt, bool blocked) {
  if (blocked) return 3u;
  return attempt < 3u ? attempt : 3u;
}
inline float goal_progress_velocity(u32 done_tasks, u32 elapsed_sec) {
  return elapsed_sec ? (float(done_tasks) * 60.f / float(elapsed_sec)) : 0.f;
}
inline u32 plan_slack_ms(u32 deadline_ms, u32 elapsed_ms, u32 rem_est_ms) {
  u32 total = elapsed_ms + rem_est_ms;
  return deadline_ms > total ? (deadline_ms - total) : 0u;
}
inline u8 agent_conflict_resolve(u8 pri_a, u8 risk_a, u8 pri_b, u8 risk_b) {
  if (pri_a != pri_b) return pri_a > pri_b ? 1u : 2u;
  return risk_a <= risk_b ? 1u : 2u;
}
// D21P18-P20: Plan cycle-free check, "TRPA" header & D21-A self-check
inline bool plan_cycle_free(const u16* dep_mask, u8 n) {
  u16 done = 0u;
  for (u8 it=0; it<n; ++it) {
    bool prog = false;
    for (u8 i=0; i<n; ++i)
      if (!(done & u16(1u << i)) && ((done & dep_mask[i]) == dep_mask[i])) {
        done = u16(done | u16(1u << i)); prog = true;
      }
    if (!prog) break;
  }
  return done == u16((1u << n) - 1u);
}
struct PlanHeaderA { u32 magic, ver, task_count, checksum; };
inline PlanHeaderA make_plan_header(u32 tasks) {
  return PlanHeaderA{0x41505254u, 1u, tasks, tasks ^ 0x6A09E667u};
}
inline bool plan_a_self_check() {
  TaskPlan16 tp; tp.add(0u, 100u, 5u); tp.add(0b01u, 200u, 9u);
  int r0 = tp.next_ready_idx(); tp.mark_done(0u);
  return r0 == 0 && tp.next_ready_idx() == 1 && plan_completion_pm(tp) == 500u &&
         make_plan_header(2u).magic == 0x41505254u;
}
} // namespace tr::d21
