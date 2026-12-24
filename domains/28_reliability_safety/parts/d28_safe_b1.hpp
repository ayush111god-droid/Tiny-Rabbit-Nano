#pragma once
#include <cstdint>
#include "d28_safe_a2.hpp"
namespace tr::d28 {
// D28P21-P24: 3-Board ESP32 TMR 2-of-3 voter, availability & MTBF/MTTR
inline bool tmr_vote_u32(u32 a, u32 b, u32 c, u32& out) {
  if (a == b || a == c) { out = a; return true; }
  if (b == c) { out = b; return true; }
  return false;
}
inline float availability_ratio(float mtbf_s, float mttr_s) {
  float denom = mtbf_s + mttr_s;
  return denom > 1e-6f ? (mtbf_s / denom) : 0.f;
}
inline bool sla_nines_ok(float avail, float min_avail) { return avail >= min_avail; }
// D28P25-P27: Cluster heartbeat quorum & Wi-Fi/BT OFF isolation check (Board B)
inline bool cluster_quorum_alive(u8 alive_nodes, u8 total_nodes) {
  return total_nodes > 0u && (u16(alive_nodes) * 2u > u16(total_nodes));
}
inline bool board_b_radio_isolated(bool wifi_on, bool bt_on) { return !wifi_on && !bt_on; }
// D28P28-P30: Chaos fault injection guard & error budget remaining
inline bool chaos_fault_allowed(bool prod_mode, bool safety_armed, u8 blast_radius) {
  return !prod_mode && safety_armed && blast_radius <= 1u;
}
inline u16 error_budget_rem_pm(u16 budget_pm, u16 burned_pm) {
  return burned_pm >= budget_pm ? 0u : u16(budget_pm - burned_pm);
}
} // namespace tr::d28
