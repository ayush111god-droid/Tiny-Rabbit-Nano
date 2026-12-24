#pragma once
#include <cstdint>
#include "d28_safe_a1.hpp"
namespace tr::d28 {
// D28P11-P14: 8-rule VAJRA policy table
struct SafetyRule { u16 id=0; u8 severity=0, hard_block=0; u32 mask=0; };
struct VajraPolicy8 {
  SafetyRule r[8]{}; u8 count=0;
  bool add(const SafetyRule& x) { if (count >= 8u || x.id == 0u) return false; r[count++] = x; return true; }
  bool evaluate_blocked(u32 trigger_mask) const {
    for (u8 i = 0u; i < count; ++i)
      if (r[i].hard_block && (r[i].mask & trigger_mask) != 0u) return true;
    return false;
  }
};
// D28P15-P18: Fail-safe mode, redline capability lock & burst rate guard
inline bool fail_safe_mode_active(bool sensor_lost, bool comms_lost, bool gpio4_stop) {
  return sensor_lost || comms_lost || gpio4_stop;
}
inline bool redline_capability_allowed(bool is_redline, bool owner_unlock) {
  return !is_redline || owner_unlock;
}
inline bool rate_burst_safe(u16 rps, u16 max_rps) { return rps <= max_rps; }
// D28P19-P20: D28-A self-check
inline bool safe_a_self_check() {
  VajraState ok{};
  return !vajra_halted(ok) &&
         !spi_voltage_interlock_ok(3300u, 1800u, true) &&
         !spi_voltage_interlock_ok(3300u, 3300u, false) &&
         spi_voltage_interlock_ok(3300u, 3300u, true);
}
} // namespace tr::d28
