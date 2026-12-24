#pragma once
#include <cstdint>
namespace tr::d28 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// D28P01-P03: VAJRA-KERNEL halt state, GPIO 4 ROBOT_STOP & SPI voltage-domain interlock
struct VajraState { u8 gpio4_stop=0, thermal_trip=0, voltage_fault=0, policy_lock=0, wdt_trip=0; };
inline bool vajra_halted(const VajraState& s) {
  return s.gpio4_stop || s.thermal_trip || s.voltage_fault || s.policy_lock || s.wdt_trip;
}
inline bool spi_voltage_interlock_ok(u16 bus_mv, u16 chip_mv, bool part_verified) {
  return part_verified && bus_mv > 0u && bus_mv == chip_mv;
}
// D28P04-P07: Watchdog timer, prompt-injection defense & Chanakya 4-tier escalation
inline bool watchdog_alive(u32 last_kick_ms, u32 now_ms, u32 timeout_ms) {
  return now_ms >= last_kick_ms && (now_ms - last_kick_ms) <= timeout_ms;
}
inline bool prompt_injection_safe(bool untrusted_src, bool tries_override, bool tries_exfil) {
  if (!untrusted_src) return true;
  return !tries_override && !tries_exfil;
}
inline u8 chanakya_escalation_level(u8 severity, u8 repeats) {
  if (severity >= 3u) return 3u;           // Danda (halt)
  if (severity == 2u || repeats >= 3u) return 2u; // Bheda (isolate)
  if (severity == 1u || repeats >= 1u) return 1u; // Dana (throttle)
  return 0u;                               // Sama (advise)
}
// D28P08-P10: ESP32 brownout & thermal guards
inline bool brownout_voltage_ok(u16 vcc_mv, u16 min_mv) { return vcc_mv >= min_mv; }
inline bool esp32_temp_safe(i32 temp_c, i32 max_c) { return temp_c <= max_c; }
} // namespace tr::d28
