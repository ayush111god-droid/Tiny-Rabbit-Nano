#pragma once
#include <cstdint>
#include "d08_cpu_a2.hpp"
namespace tr::d08 {
inline std::uint32_t swar_add_u8x4(std::uint32_t a, std::uint32_t b) {
  std::uint32_t s = (a & 0x7F7F7F7Fu) + (b & 0x7F7F7F7Fu);
  return s ^ ((a ^ b) & 0x80808080u);
}
inline std::uint8_t fast_popcnt32(std::uint32_t x) {
  x = x - ((x >> 1) & 0x55555555u);
  x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
  return std::uint8_t((((x + (x >> 4)) & 0x0F0F0F0Fu) * 0x01010101u) >> 24);
}
inline std::uint32_t peasant_mul_u32(std::uint32_t a, std::uint32_t b) {
  std::uint32_t r = 0u;
  while (b) { if (b & 1u) r += a; a <<= 1u; b >>= 1u; }
  return r;
}
inline std::int32_t unrolled_dot_i8(const std::int8_t* a, const std::int8_t* b, std::uint32_t n) {
  std::int32_t s = 0; std::uint32_t i = 0u;
  for (; i + 4u <= n; i += 4u)
    s += int(a[i])*b[i] + int(a[i+1])*b[i+1] + int(a[i+2])*b[i+2] + int(a[i+3])*b[i+3];
  for (; i < n; ++i) s += int(a[i]) * b[i];
  return s;
}
} // namespace tr::d08
