#pragma once
#include <cstdint>
#include "d22_tool_a1.hpp"
namespace tr::d22 {
// D22P11-P12: Tool call request & result envelopes
struct ToolCallReq {
  u32 call_id=0; u16 tool_id=0; u32 args_hash=0, provided_args=0;
  u32 est_cost=0, est_ms=0; u8 dry_run=0;
};
struct ToolCallRes {
  u32 call_id=0; u8 status=0; u32 latency_ms=0, out_bytes=0, out_hash=0;
};
// D22P13-P15: Best tool selector, Panini Apavada specific override & parallel safety
inline u16 tool_select_best(const ToolRegistry16& reg, u32 req_caps, bool offline_only, u8 max_risk) {
  u16 best_id = 0u; u8 best_risk = 255u; u32 best_ms = 0xFFFFFFFFu;
  for (u8 i=0; i<reg.count; ++i) {
    const ToolSpec& s = reg.items[i];
    if (!tool_capability_match(s.caps, req_caps)) continue;
    if (offline_only && !s.offline_ok) continue;
    if (s.risk_tier > max_risk) continue;
    if (s.risk_tier < best_risk || (s.risk_tier == best_risk && s.timeout_ms < best_ms)) {
      best_id = s.id; best_risk = s.risk_tier; best_ms = s.timeout_ms;
    }
  }
  return best_id;
}
inline u16 panini_apavada_tool_override(u16 spec_id, bool spec_ok, u16 gen_id) {
  return (spec_ok && spec_id != 0u) ? spec_id : gen_id;
}
inline bool tool_batch_parallel_ok(bool side_a, bool side_b, u32 res_a, u32 res_b) {
  if (!side_a && !side_b) return true;
  return (res_a & res_b) == 0u;
}
// D22P16-P20: Budget, payload, rate limit, canonical hash & D22-A self-check
inline bool tool_cost_within_budget(u32 spent, u32 est, u32 budget) {
  return u64(spent) + u64(est) <= u64(budget);
}
inline bool tool_payload_size_ok(u32 bytes, u32 max_bytes) { return bytes <= max_bytes; }
inline bool tool_rate_limit_allow(u16 used, u16 limit) { return used < limit; }
inline u32 tool_call_canonical_hash(const ToolCallReq& r) {
  u32 h = 2166136261u ^ r.call_id; h *= 16777619u;
  h ^= (u32(r.tool_id) << 16) ^ r.provided_args; h *= 16777619u;
  h ^= r.args_hash ^ u32(r.dry_run); h *= 16777619u;
  return h;
}
inline bool tool_a_self_check() {
  ToolRegistry16 r;
  r.add({10u, 0b11u, 0b01u, 0b10u, 1u, 0u, 1u, 200u});
  r.add({20u, 0b11u, 0b01u, 0b10u, 0u, 0u, 1u, 300u});
  return tool_select_best(r, 0b11u, true, 1u) == 20u &&
         tool_schema_valid(0b01u, 0b10u, 0b11u) &&
         !tool_schema_valid(0b01u, 0b10u, 0b100u);
}
} // namespace tr::d22
