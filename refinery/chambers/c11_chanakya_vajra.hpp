#pragma once
#include <cstdint>
#include "c10_kalachakra_mem.hpp"
namespace tr::refinery {
// Chamber 11 (P1501-P1650): Chanakya 4-Upaya Escalation & VAJRA Safety Filter
// P1501-P1550: Chanakya Upaya ladder (Sama -> Dana -> Bheda -> Danda/GPIO4 halt)
enum class UpayaTier : u8 { SAMA=0, DANA=1, BHEDA=2, DANDA=3 };
inline UpayaTier chanakya_escalate(u8 risk_level, bool gpio4_stop, bool policy_breach) {
  if (gpio4_stop || policy_breach || risk_level >= 3u) return UpayaTier::DANDA;
  if (risk_level == 2u) return UpayaTier::BHEDA;
  if (risk_level == 1u) return UpayaTier::DANA;
  return UpayaTier::SAMA;
}
// P1551-P1610: Hardware & Thermal Interlocks for GLUTTONY Refinery
constexpr u64 GLUTTONY_SD_CAP_BYTES = 15ULL * 1024ULL * 1024ULL * 1024ULL; // 15 GiB
constexpr i32 TERMUX_MAX_TEMP_MC    = 45000; // 45.0 C safe ceiling
inline bool gluttony_sd_cap_ok(u64 projected_bytes) {
  return projected_bytes <= GLUTTONY_SD_CAP_BYTES;
}
inline bool termux_thermal_ok(i32 temp_mc) { return temp_mc > 0 && temp_mc <= TERMUX_MAX_TEMP_MC; }
inline bool spi_chip_interlock_ok(bool voltage_confirmed, bool chip_wired) {
  return !chip_wired || voltage_confirmed; // NEVER wire external SPI chip unverified
}
inline bool vajra_refinery_gate(u8 risk, bool gpio4_stop, bool spi_v_ok, bool spi_wired,
                                u64 sd_bytes, i32 temp_mc) {
  return chanakya_escalate(risk, gpio4_stop, false) != UpayaTier::DANDA &&
         spi_chip_interlock_ok(spi_v_ok, spi_wired) &&
         gluttony_sd_cap_ok(sd_bytes) && termux_thermal_ok(temp_mc);
}
// P1611-P1650: Chamber 11 self-check
inline bool chamber11_self_check() {
  return chanakya_escalate(0u, false, false) == UpayaTier::SAMA &&
         chanakya_escalate(0u, true, false) == UpayaTier::DANDA &&
         !spi_chip_interlock_ok(false, true) && spi_chip_interlock_ok(false, false) &&
         vajra_refinery_gate(1u, false, false, false, 1000000ULL, 38000);
}
} // namespace tr::refinery
