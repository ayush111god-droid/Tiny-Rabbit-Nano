#pragma once
#include <cstdint>
#include "d10_edge_b2.hpp"
namespace tr::d10 {
inline std::uint8_t termux_safe_threads(std::uint8_t cores, std::int32_t temp_mc) {
  if (cores == 0u) return 1u;
  if (temp_mc > 45000) return 1u;
  if (temp_mc >= 41000) return std::uint8_t(cores > 2u ? cores / 2u : 1u);
  return cores;
}
inline bool edge_sd_quota_ok(std::uint64_t used, std::uint64_t add, std::uint64_t cap) {
  return used <= cap && add <= (cap - used);
}
inline bool edge_battery_ok(std::uint8_t pct, bool charging) { return charging || pct >= 20u; }
} // namespace tr::d10
