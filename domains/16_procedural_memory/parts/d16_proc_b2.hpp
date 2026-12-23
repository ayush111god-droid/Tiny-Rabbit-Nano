#pragma once
#include <cstdint>
#include <cmath>
#include "d16_proc_b1.hpp"
namespace tr::d16 {
// D16P31-P33: 8-entry circular execution trace, recent pass rate & drift detector
struct SkillTraceEntry { u32 skill_id=0; u16 step_idx=0, latency_ms=0; u8 ok=0; };
struct ProcTraceRing8 {
  SkillTraceEntry buf[8]{}; u8 head=0, count=0;
  void push(u32 sid, u16 step, u16 lat_ms, bool ok) {
    buf[head] = {sid, step, lat_ms, u8(ok ? 1u : 0u)};
    head = u8((head + 1u) & 7u);
    if (count < 8u) ++count;
  }
};
inline float proc_trace_pass_rate(const ProcTraceRing8& tr) {
  if (!tr.count) return 1.f;
  u32 ok = 0u; for (u8 i=0; i<tr.count; ++i) ok += tr.buf[i].ok;
  return float(ok) / float(tr.count);
}
inline bool proc_detect_drift(float baseline_sr, float recent_sr, float tol=0.12f) {
  return (baseline_sr - recent_sr) > tol;
}
// D16P34-P36: Macro extraction worth, unused decay & conflict priority
inline bool proc_extract_macro_worth(u32 seq_freq, u16 seq_len) { return seq_freq >= 3u && seq_len >= 2u; }
inline float proc_decay_unused(float priority, u32 idle_days, float half_life=30.f) {
  return priority * std::exp(-0.69314718f * float(idle_days) / (half_life > 1.f ? half_life : 1.f));
}
inline u8 proc_conflict_priority(u8 pri_a, bool pinned_a, u8 pri_b, bool pinned_b) {
  if (pinned_a != pinned_b) return pinned_a ? 1u : 2u;
  if (pri_a != pri_b) return (pri_a > pri_b) ? 1u : 2u;
  return 0u;
}
// D16P37-P40: Sandbox gate, checkpoint resume, Kalachakra window & D16-B self-check
inline bool proc_sandbox_mode_required(u8 risk_level, u32 runs) { return risk_level >= 2u || runs < 3u; }
inline u8 proc_checkpoint_resume_step(u8 last_ok_step, u8 total_steps) {
  return (last_ok_step + 1u < total_steps) ? u8(last_ok_step + 1u) : total_steps;
}
inline bool proc_kalachakra_window_ok(u8 cur_hour, u8 start_h, u8 end_h) {
  if (start_h <= end_h) return cur_hour >= start_h && cur_hour <= end_h;
  return cur_hour >= start_h || cur_hour <= end_h;
}
inline bool proc_b_self_check() {
  SkillDag8 dag; dag.add_node(0u); dag.add_node(1u);
  ProcTraceRing8 tr; tr.push(1u, 0u, 12u, true); tr.push(1u, 1u, 15u, true);
  return skill_dag_next_ready(dag, 0u) == 0 && skill_dag_next_ready(dag, 1u) == 1 &&
         proc_sandhi_merge(0b111u, 0b101u) && proc_trace_pass_rate(tr) > 0.99f &&
         proc_kalachakra_window_ok(23u, 22u, 4u);
}
} // namespace tr::d16
