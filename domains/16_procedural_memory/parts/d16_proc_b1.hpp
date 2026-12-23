#pragma once
#include <cstdint>
namespace tr::d16 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D16P21-P22: 4-slot parameter binding & strict type check
struct ProcParamSlot { u16 key_id=0; u8 type_id=0, bound=0; u32 val_hash=0; };
struct ProcBinding4 {
  ProcParamSlot p[4]{};
  bool bind(u8 idx, u16 key, u8 tid, u32 vh) {
    if (idx >= 4u) return false;
    p[idx] = {key, tid, 1u, vh}; return true;
  }
  bool all_bound(u8 req) const {
    if (req > 4u) return false;
    for (u8 i=0; i<req; ++i) if (!p[i].bound) return false;
    return true;
  }
};
inline bool proc_param_type_ok(u8 expected_type, u8 actual_type) { return expected_type == actual_type; }
// D16P23-P24: 8-node skill dependency DAG & next-ready scheduler
struct SkillDag8 {
  u8 dep_mask[8]{}; u8 n=0;
  bool add_node(u8 deps) { if (n >= 8u) return false; dep_mask[n++] = deps; return true; }
  bool ready(u8 idx, u8 done_mask) const {
    if (idx >= n) return false;
    return !(done_mask & u8(1u << idx)) && ((done_mask & dep_mask[idx]) == dep_mask[idx]);
  }
};
inline int skill_dag_next_ready(const SkillDag8& dag, u8 done_mask) {
  for (u8 i=0; i<dag.n; ++i) if (dag.ready(i, done_mask)) return int(i);
  return -1;
}
// D16P25-P27: Exponential retry backoff, idempotency key & retry budget guard
inline u32 proc_backoff_ms(u8 retry_idx, u32 base_ms=50u, u32 max_ms=1600u) {
  u32 shift = retry_idx > 10u ? 10u : u32(retry_idx);
  u32 ms = base_ms << shift;
  return ms > max_ms ? max_ms : ms;
}
inline u32 proc_idempotency_key(u32 skill_id, u32 args_hash, u32 epoch) {
  u32 h = 2166136261u ^ skill_id; h *= 16777619u;
  h ^= args_hash; h *= 16777619u; h ^= epoch; return h * 16777619u;
}
struct RetryBudget {
  u8 max_retries=3, used=0; u32 elapsed_ms=0, cap_ms=2000;
  bool can_retry(u32 next_ms) const { return used < max_retries && (elapsed_ms + next_ms) <= cap_ms; }
};
// D16P28-P30: Conditional branch, loop guard & Panini Sandhi boundary check
inline u16 proc_branch_select(bool cond, u16 true_step, u16 false_step) { return cond ? true_step : false_step; }
inline bool proc_loop_guard(u16 iter, u16 max_iter) { return iter < max_iter; }
inline bool proc_sandhi_merge(u32 left_out_mask, u32 right_in_mask) {
  return (left_out_mask & right_in_mask) == right_in_mask;
}
} // namespace tr::d16
