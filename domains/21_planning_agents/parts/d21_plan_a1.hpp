#pragma once
#include <cstdint>
namespace tr::d21 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D21P01-P04: 16-task HTN dependency plan, priority scheduler, completion & remaining ms
struct PlanTask { u16 id=0, dep_mask=0, est_ms=0; u8 priority=0, status=0, risk=0; };
struct TaskPlan16 {
  PlanTask t[16]{}; u8 n=0; u16 done_mask=0;
  int add(u16 deps, u16 ms, u8 pri, u8 risk=0u) {
    if (n >= 16u) return -1;
    t[n] = {u16(n), deps, ms, pri, 0u, risk}; return int(n++);
  }
  int next_ready_idx() const {
    int best = -1; u8 bp = 0u;
    for (u8 i=0; i<n; ++i) {
      if (t[i].status != 0u) continue;
      if ((done_mask & t[i].dep_mask) != t[i].dep_mask) continue;
      if (best < 0 || t[i].priority > bp) { bp = t[i].priority; best = int(i); }
    }
    return best;
  }
  bool mark_done(u8 idx) {
    if (idx >= n) return false;
    t[idx].status = 2u; done_mask = u16(done_mask | u16(1u << idx)); return true;
  }
};
inline u16 plan_completion_pm(const TaskPlan16& p) {
  if (!p.n) return 1000u;
  u32 d = 0u; for (u8 i=0; i<p.n; ++i) if (p.t[i].status == 2u) ++d;
  return u16((d * 1000u) / u32(p.n));
}
inline u32 plan_remaining_ms(const TaskPlan16& p) {
  u32 ms = 0u; for (u8 i=0; i<p.n; ++i) if (p.t[i].status != 2u) ms += p.t[i].est_ms;
  return ms;
}
// D21P05-P08: ReAct FSM, action EV, specialist role router & VAJRA HITL gate
inline u8 react_next_state(u8 cur, bool tool_needed, bool goal_met, bool err) {
  if (err) return 5u;
  if (goal_met) return 4u;
  if (cur == 0u) return tool_needed ? 1u : 3u;
  if (cur == 1u) return 2u;
  if (cur == 2u) return 3u;
  return 0u;
}
inline float agent_action_ev(float p_ok, float reward, float fail_cost) {
  return p_ok * reward - (1.f - p_ok) * fail_cost;
}
inline u8 agent_role_route(u8 task_kind) { return task_kind < 5u ? task_kind : 0u; }
inline bool vajra_hitl_required(u8 risk_0_3, bool irreversible, bool ext_side_effect) {
  return irreversible || risk_0_3 >= 2u || (risk_0_3 >= 1u && ext_side_effect);
}
// D21P09-P10: Critical dependency depth & agent step/time budget guard
inline u8 plan_critical_depth(const u16* deps, u8 n) {
  u8 dp[16]{}; u8 mx = 0u;
  for (u8 i=0; i<n && i<16u; ++i) {
    u8 best = 0u;
    for (u8 j=0; j<i; ++j) if (deps[i] & u16(1u << j)) if (dp[j] > best) best = dp[j];
    dp[i] = u8(best + 1u);
    if (dp[i] > mx) mx = dp[i];
  }
  return mx;
}
inline bool agent_step_budget_ok(u16 used, u16 max_s, u32 el_ms, u32 max_ms) {
  return used < max_s && el_ms <= max_ms;
}
} // namespace tr::d21
