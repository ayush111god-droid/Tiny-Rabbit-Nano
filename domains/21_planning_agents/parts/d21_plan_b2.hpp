#pragma once
#include <cstdint>
#include "d21_plan_b1.hpp"
namespace tr::d21 {
// D21P31-P33: Milestone check, specialist handoff guard & cost overrun %
struct PlanMilestone { u16 id=0, req_mask=0; u8 reached=0; };
inline bool milestone_check(PlanMilestone& ms, u16 done_mask) {
  if ((done_mask & ms.req_mask) == ms.req_mask) ms.reached = 1u;
  return ms.reached != 0u;
}
inline bool agent_handoff_valid(u8 from_role, u8 to_role, bool payload_ok) {
  return payload_ok && from_role != to_role && to_role < 5u;
}
inline float plan_cost_overrun_pct(u32 est, u32 actual) {
  if (!est || actual <= est) return 0.f;
  return (float(actual - est) * 100.f) / float(est);
}
// D21P34-P36: Heartbeat watchdog, parallel subgoal merge & trust-risk autonomy tier
inline bool agent_watchdog_expired(u32 now_ms, u32 last_hb_ms, u32 timeout_ms) {
  return now_ms >= last_hb_ms && (now_ms - last_hb_ms) > timeout_ms;
}
inline bool plan_merge_subgoal_ok(u32 mask_a, u32 mask_b, u32 conflict_mask) {
  return ((mask_a & mask_b) & conflict_mask) == 0u;
}
inline u8 agent_autonomy_level(u8 trust_0_100, u8 risk_0_3) {
  if (risk_0_3 >= 3u || trust_0_100 < 40u) return 0u;
  if (risk_0_3 == 2u || trust_0_100 < 70u) return 1u;
  if (risk_0_3 == 1u || trust_0_100 < 90u) return 2u;
  return 3u;
}
// D21P37-P40: Retry backoff, Kalachakra wake trigger, digest & D21-B self-check
inline u32 plan_retry_policy_ms(u8 attempt, u32 base_ms=100u) {
  u32 sh = attempt > 6u ? 6u : u32(attempt);
  return base_ms << sh;
}
inline bool kalachakra_schedule_due(u32 now_sec, u32 next_run_sec) { return now_sec >= next_run_sec; }
inline u32 plan_b_digest(u32 bb_val, u8 pending) { return bb_val ^ (u32(pending) * 2654435761u); }
inline bool plan_b_self_check() {
  AgentBlackboard8 bb; bb.write(1u, 10u, 0xCAFEu, 1u);
  AgentMailbox8 mb; mb.push({1u, 2u, 0u, 0x1234u});
  AgentMsg out{}; bool popped = mb.pop(out);
  return bb.read(1u) == 0xCAFEu && popped && out.payload_hash == 0x1234u &&
         panini_kriya_goal_match(0b111u, 0b101u) && agent_autonomy_level(95u, 0u) == 3u;
}
} // namespace tr::d21
