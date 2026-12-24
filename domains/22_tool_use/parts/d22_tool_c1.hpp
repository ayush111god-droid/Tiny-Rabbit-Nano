#pragma once
#include <cstdint>
#include "d22_tool_a2.hpp"
#include "d22_tool_b2.hpp"
namespace tr::d22 {
// D22P41-P42: 8-event tool invocation audit ring & FNV-1a chain digest
struct ToolAuditEntry { u32 call_id=0; u16 tool_id=0; u8 status=0, risk_tier=0; u32 ts_ms=0; };
struct ToolAuditRing8 {
  ToolAuditEntry ev[8]{}; u8 count=0;
  bool record(const ToolAuditEntry& e) { if (count >= 8u) return false; ev[count++] = e; return true; }
};
inline u32 tool_audit_checksum(const ToolAuditRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= log.ev[i].call_id ^ (u32(log.ev[i].tool_id) << 16); h *= 16777619u;
    h ^= u32(log.ev[i].status) ^ (u32(log.ev[i].risk_tier) << 8) ^ log.ev[i].ts_ms; h *= 16777619u;
  }
  return h;
}
// D22P43-P46: VAJRA/GPIO4 gate, secret redaction, ESP32 UART bridge & Ghanapatha roundtrip
inline bool tool_vajra_gate_ok(bool gpio4_stop, u8 risk_tier, bool user_approved) {
  if (gpio4_stop) return false;
  return risk_tier < 2u || user_approved;
}
inline bool tool_secret_redaction_ok(bool has_secret, bool redacted) { return !has_secret || redacted; }
inline bool tool_esp32_uart_frame_ok(u16 payload_b, u32 baud, bool crc_ok) {
  return payload_b > 0u && payload_b <= 256u && baud == 115200u && crc_ok;
}
inline bool ghanapatha_tool_roundtrip_ok(u32 in_hash, u32 inv_hash) {
  return in_hash != 0u && in_hash == inv_hash;
}
// D22P47-P50: Darwin-Godel tool router upgrade, quota & replay fixture match
inline bool darwin_godel_tool_upgrade(float c_ok, float b_ok, float c_ms, float b_ms) {
  if (c_ok >= b_ok + 0.02f) return true;
  return c_ok >= b_ok && b_ms > 1e-3f && c_ms <= (b_ms * 0.85f);
}
inline u32 tool_quota_remaining(u32 limit, u32 used) { return used >= limit ? 0u : (limit - used); }
inline bool tool_mock_replay_match(u32 live_h, u32 fix_h) { return live_h != 0u && live_h == fix_h; }
} // namespace tr::d22
