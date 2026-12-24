#pragma once
#include <cstdint>
#include "d22_tool_b1.hpp"
namespace tr::d22 {
// D22P31-P33: 8-step tool pipeline & dataflow verification
struct ToolChainStep { u16 tool_id=0; u32 in_mask=0, out_mask=0; u8 optional_step=0; };
struct ToolPipeline8 {
  ToolChainStep s[8]{}; u8 count=0;
  bool add(const ToolChainStep& step) { if (count >= 8u) return false; s[count++] = step; return true; }
  bool dataflow_valid(u32 init_mask) const {
    u32 avail = init_mask;
    for (u8 i=0; i<count; ++i) {
      if ((avail & s[i].in_mask) != s[i].in_mask) {
        if (!s[i].optional_step) return false;
      } else {
        avail |= s[i].out_mask;
      }
    }
    return true;
  }
};
// D22P34-P36: Panini Sandhi pipe compatibility, fallback & streaming chunk guard
inline bool panini_sandhi_pipe_compat(u16 out_type, u16 in_type) {
  return out_type != 0u && (out_type == in_type || in_type == 0xFFFFu);
}
inline u16 tool_fallback_select(u16 primary_id, bool primary_ok, u16 fallback_id) {
  return primary_ok ? primary_id : fallback_id;
}
inline bool tool_streaming_chunk_ok(u32 chunk_b, u32 max_chunk, u32 total_b, u32 max_total) {
  return chunk_b > 0u && chunk_b <= max_chunk && total_b <= max_total;
}
// D22P37-P40: Error rate per-mille, SLO health & D22-B self-check
inline u16 tool_error_rate_pm(u32 errs, u32 calls) {
  return calls ? u16((u64(errs) * 1000ull) / u64(calls)) : 0u;
}
inline bool tool_slo_healthy(u16 err_pm, u16 max_err_pm, u32 p95_ms, u32 max_p95_ms) {
  return err_pm <= max_err_pm && p95_ms <= max_p95_ms;
}
inline bool tool_b_self_check() {
  ToolPipeline8 p;
  p.add({1u, 0b001u, 0b010u, 0u}); p.add({2u, 0b010u, 0b100u, 0u});
  ToolCircuit c{}; circuit_record_fail(c, 100u, 500u);
  return p.dataflow_valid(0b001u) && !p.dataflow_valid(0u) &&
         circuit_allow(c, 200u) && tool_slo_healthy(10u, 25u, 180u, 250u);
}
} // namespace tr::d22
