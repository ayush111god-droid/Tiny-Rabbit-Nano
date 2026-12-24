#pragma once
#include <cstdint>
#include "d24_math_a1.hpp"
namespace tr::d24 {
// D24P11-P15: Exact reduced 64-bit rational arithmetic
struct Rat64 { i64 num=0, den=1; };
inline Rat64 rat_make(i64 n, i64 d) {
  if (d == 0) return {0, 0};
  if (d < 0) { n = -n; d = -d; }
  i64 g = aryabhata_gcd(n, d);
  return {n / g, d / g};
}
inline Rat64 rat_add(Rat64 a, Rat64 b) { return rat_make(a.num * b.den + b.num * a.den, a.den * b.den); }
inline Rat64 rat_mul(Rat64 a, Rat64 b) { return rat_make(a.num * b.num, a.den * b.den); }
inline Rat64 rat_div(Rat64 a, Rat64 b) { return rat_make(a.num * b.den, a.den * b.num); }
inline bool rat_eq(Rat64 a, Rat64 b) { return a.den != 0 && b.den != 0 && a.num == b.num && a.den == b.den; }
// D24P16-P18: Kuttaka/CRT pair, Aryabhata integer sqrt & stack bitset prime count
inline bool crt_pair(i64 r1, i64 m1, i64 r2, i64 m2, i64& out_r, i64& out_m) {
  KuttakaRes k = aryabhata_kuttaka(m1, m2);
  if ((r2 - r1) % k.g != 0) return false;
  i64 lcm = (m1 / k.g) * m2;
  i64 step = ((r2 - r1) / k.g) * k.x % (m2 / k.g);
  i64 ans = (r1 + m1 * step) % lcm;
  out_r = ans < 0 ? (ans + lcm) : ans;
  out_m = lcm;
  return true;
}
inline u64 int_sqrt_floor(u64 n) {
  u64 lo = 0ull, hi = n < 4294967295ull ? n : 4294967295ull;
  while (lo < hi) {
    u64 mid = lo + ((hi - lo + 1ull) >> 1);
    if (mid <= n / (mid ? mid : 1ull)) lo = mid; else hi = mid - 1ull;
  }
  return lo;
}
inline u16 sieve_prime_count(u32 limit) {
  if (limit < 2u) return 0u;
  if (limit > 255u) limit = 255u;
  u8 comp[32]{};
  u16 cnt = 0u;
  for (u32 i = 2u; i <= limit; ++i) {
    if (!(comp[i >> 3] & (1u << (i & 7u)))) {
      ++cnt;
      for (u32 j = i * i; j <= limit; j += i) comp[j >> 3] |= u8(1u << (j & 7u));
    }
  }
  return cnt;
}
// D24P19-P20: D24-A self-check
inline bool math_a_self_check() {
  return aryabhata_gcd(48, 18) == 6 && kuttaka_mod_inv(3, 11) == 4 &&
         pingala_meru_binom(10u, 3u) == 120ull && sieve_prime_count(100u) == 25u;
}
} // namespace tr::d24
