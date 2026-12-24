#pragma once
#include <cstdint>
#include "d22_tool_a2.hpp"
namespace tr::d22 {
// D22P21-P23: Circuit breaker & exponential retry backoff
struct ToolCircuit { u8 failures=0, threshold=3; u32 open_until_ms=0; };
inline bool circuit_allow(const ToolCircuit& c, u32 now_ms) {
  return c.failures < c.threshold || now_ms >= c.open_until_ms;
}
inline void circuit_record_fail(ToolCircuit& c, u32 now_ms, u32 cooldown_ms) {
  if (c.failures < 255u) ++c.failures;
  if (c.failures >= c.threshold) c.open_until_ms = now_ms + cooldown_ms;
}
inline void circuit_record_ok(ToolCircuit& c) { c.failures = 0u; c.open_until_ms = 0u; }
inline u32 tool_retry_backoff_ms(u8 attempt, u32 base_ms, u32 cap_ms) {
  u32 shift = attempt > 10u ? 10u : u32(attempt);
  u64 v = u64(base_ms) << shift;
  return v > u64(cap_ms) ? cap_ms : u32(v);
}
inline bool tool_should_retry(u8 status, u8 attempt, u8 max_attempts) {
  return status == 1u && attempt < max_attempts;
}
// D22P24-P26: 8-slot TTL tool result cache
struct ToolCacheEntry { u16 tool_id=0; u32 args_hash=0, out_hash=0, expires_ms=0; };
struct ToolCache8 {
  ToolCacheEntry e[8]{}; u8 count=0;
  bool put(const ToolCacheEntry& x) {
    for (u8 i=0; i<count; ++i)
      if (e[i].tool_id == x.tool_id && e[i].args_hash == x.args_hash) { e[i] = x; return true; }
    if (count >= 8u) return false;
    e[count++] = x; return true;
  }
  const ToolCacheEntry* lookup(u16 tid, u32 ah, u32 now_ms) const {
    for (u8 i=0; i<count; ++i)
      if (e[i].tool_id == tid && e[i].args_hash == ah && now_ms < e[i].expires_ms) return &e[i];
    return nullptr;
  }
};
// D22P27-P30: Output schema, latency EMA, Pramana trust & sandbox policy
inline bool tool_output_schema_ok(u32 req_fields, u32 got_fields) { return (got_fields & req_fields) == req_fields; }
inline float tool_latency_ema_ms(float prev, u32 obs_ms, float alpha) {
  return prev * (1.f - alpha) + float(obs_ms) * alpha;
}
inline u8 pramana_tool_result_trust(bool schema_ok, bool hash_ok, bool signed_src) {
  if (!schema_ok) return 0u;
  return u8(1u + (hash_ok ? 1u : 0u) + (signed_src ? 1u : 0u));
}
inline bool tool_sandbox_policy_ok(u32 req_sys, u32 allow_sys, bool net_req, bool net_ok) {
  return ((req_sys & allow_sys) == req_sys) && (!net_req || net_ok);
}
} // namespace tr::d22
