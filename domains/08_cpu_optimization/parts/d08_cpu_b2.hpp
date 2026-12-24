#pragma once
#include <cstdint>
#include "d08_cpu_b1.hpp"
namespace tr::d08 {
inline std::uint32_t align_cache32(std::uint32_t bytes) { return (bytes + 31u) & ~31u; }
inline std::int32_t branchless_clamp_i32(std::int32_t v, std::int32_t lo, std::int32_t hi) {
  v = v < lo ? lo : v; return v > hi ? hi : v;
}
inline bool cpu_b_self_check() {
  const std::int8_t a[4]={1,-2,3,-4}, b[4]={2,3,4,5};
  return swar_add_u8x4(0x01020304u, 0x01010101u) == 0x02030405u &&
         fast_popcnt32(0xF0F00F0Fu) == 16u && peasant_mul_u32(13u, 17u) == 221u &&
         unrolled_dot_i8(a, b, 4u) == -12 && align_cache32(33u) == 64u &&
         branchless_clamp_i32(200, -128, 127) == 127 && cpu_a_self_check();
}
} // namespace tr::d08
