#pragma once
#include <cstdint>
namespace tr::d22 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// D22P01-P02: Tool specification & 16-slot static tool registry
struct ToolSpec {
  u16 id=0; u32 caps=0, req_args=0, opt_args=0;
  u8 risk_tier=0, side_effect=0, offline_ok=1; u32 timeout_ms=1000u;
};
struct ToolRegistry16 {
  ToolSpec items[16]{}; u8 count=0;
  bool add(const ToolSpec& s) { if (count >= 16u || s.id == 0u) return false; items[count++] = s; return true; }
  const ToolSpec* find(u16 id) const {
    for (u8 i=0; i<count; ++i) if (items[i].id == id) return &items[i];
    return nullptr;
  }
  u8 count_offline() const {
    u8 n=0; for (u8 i=0; i<count; ++i) if (items[i].offline_ok) ++n;
    return n;
  }
};
// D22P03-P06: Schema validation, Panini Karaka role binding, XGrammar mask & arg checks
inline bool tool_schema_valid(u32 req_args, u32 opt_args, u32 provided) {
  return ((provided & req_args) == req_args) && ((provided & ~(req_args | opt_args)) == 0u);
}
inline float karaka_arg_binding_score(u8 matched_roles, u8 required_roles) {
  if (required_roles == 0u) return 1.f;
  return matched_roles >= required_roles ? 1.f : (float(matched_roles) / float(required_roles));
}
inline bool xgrammar_token_mask_ok(u32 allowed_mask, u8 token_slot) {
  return token_slot < 32u && ((allowed_mask & (1u << token_slot)) != 0u);
}
inline bool tool_arg_range_ok(i32 v, i32 lo, i32 hi) { return v >= lo && v <= hi; }
inline bool tool_arg_enum_ok(u8 v, u32 allowed_bits) { return v < 32u && ((allowed_bits & (1u << v)) != 0u); }
// D22P07-P10: Idempotency key, capability match & clamped timeout
inline u32 tool_idempotency_key(u16 tool_id, u32 args_hash, u32 req_seq) {
  u32 h = 2166136261u ^ u32(tool_id); h *= 16777619u;
  h ^= args_hash; h *= 16777619u; h ^= req_seq; h *= 16777619u;
  return h;
}
inline bool tool_capability_match(u32 tool_caps, u32 req_caps) { return (tool_caps & req_caps) == req_caps; }
inline u32 tool_timeout_clamped(u32 req_ms, u32 lo_ms, u32 hi_ms) {
  return req_ms < lo_ms ? lo_ms : (req_ms > hi_ms ? hi_ms : req_ms);
}
} // namespace tr::d22
