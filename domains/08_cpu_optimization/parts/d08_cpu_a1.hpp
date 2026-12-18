#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::d08 {
using i8=int8_t; using u8=uint8_t; using u16=uint16_t; using i32=int32_t; using u32=uint32_t; using u64=uint64_t;
// D08P01-P02: SWAR 4-lane parallel u8 saturating add & exact average
inline u32 swar_add_4xu8_sat(u32 a, u32 b) {
  u32 r=0;
  for (int i=0;i<4;++i) {
    u32 s = ((a>>(8*i))&0xFFu) + ((b>>(8*i))&0xFFu);
    r |= (s>255u?255u:s) << (8*i);
  }
  return r;
}
inline u32 swar_avg_4xu8(u32 a, u32 b) { return (a & b) + (((a ^ b) & 0xFEFEFEFEu) >> 1u); }
// D08P03: 4-lane int8 SDOT-equivalent helper
inline i32 swar_dot_4xi8(const i8 a[4], const i8 b[4]) {
  return i32(a[0])*b[0] + i32(a[1])*b[1] + i32(a[2])*b[2] + i32(a[3])*b[3];
}
// D08P04: Egyptian peasant shift-and-add multiply (zero hardware MUL)
inline i32 peasant_mul_i32(i32 a, i32 b) {
  bool neg = (a < 0) ^ (b < 0);
  u32 x = a < 0 ? u32(-a) : u32(a), y = b < 0 ? u32(-b) : u32(b), acc = 0;
  while (y) { if (y & 1u) acc += x; x <<= 1u; y >>= 1u; }
  return neg ? -i32(acc) : i32(acc);
}
// D08P05: Pingala Chhandahshastra O(log e) modular binary exponentiation
inline u64 pingala_pow_mod(u64 base, u64 exp, u64 mod) {
  if (mod <= 1ull) return 0ull;
  u64 res = 1ull; base %= mod;
  while (exp) { if (exp & 1ull) res = (res * base) % mod; base = (base * base) % mod; exp >>= 1ull; }
  return res;
}
// D08P06: Sunzi CRT 2-modulus reconstructor (coprime m1, m2)
inline u32 crt_reconstruct_2(u32 r1, u32 m1, u32 r2, u32 m2) {
  u32 x = r1 % m1;
  while (x % m2 != (r2 % m2)) x += m1;
  return x % (m1 * m2);
}
// D08P07-P10: Branchless clamp/abs, portable ctz & clz
inline i32 branchless_clamp(i32 x, i32 lo, i32 hi) { return x<lo?lo:(x>hi?hi:x); }
inline i32 branchless_abs(i32 x) { i32 m = x >> 31; return (x ^ m) - m; }
inline u32 ctz_u32(u32 x) {
  if (!x) return 32u;
  u32 n=0; while (!(x & 1u)) { x >>= 1u; ++n; } return n;
}
inline u32 clz_u32(u32 x) {
  if (!x) return 32u;
  u32 n=0; while (!(x & 0x80000000u)) { x <<= 1u; ++n; } return n;
}
} // namespace tr::d08
