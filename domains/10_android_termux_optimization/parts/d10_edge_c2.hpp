#pragma once
#include <cstdint>
#include "d10_edge_c1.hpp"
namespace tr::d10 {
struct EdgeLockHeader { std::uint32_t magic=0; std::uint16_t dom=0, parts=0; std::uint32_t crc=0; };
inline EdgeLockHeader make_edge_lock_hdr(std::uint16_t parts) {
  EdgeLockHeader h{0x52455254u, 10u, parts, 0u};
  h.crc = h.magic ^ (std::uint32_t(h.dom) << 16) ^ std::uint32_t(h.parts); return h;
}
inline bool edge_lock_hdr_valid(const EdgeLockHeader& h) {
  return h.magic == 0x52455254u && h.dom == 10u && h.parts == 60u &&
         h.crc == (h.magic ^ (std::uint32_t(h.dom) << 16) ^ std::uint32_t(h.parts));
}
inline bool edge_c_self_check() {
  return termux_safe_threads(8u, 38000) == 8u && termux_safe_threads(8u, 46000) == 1u &&
         edge_sd_quota_ok(100u, 50u, 200u) && edge_battery_ok(15u, true) &&
         !edge_battery_ok(15u, false) && edge_lock_hdr_valid(make_edge_lock_hdr(60u));
}
inline bool domain10_full_lock() { return edge_b_self_check() && edge_c_self_check(); }
} // namespace tr::d10
