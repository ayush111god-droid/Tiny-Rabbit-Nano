#pragma once
#include <cstdint>
namespace tr::d24 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t;
using i32 = std::int32_t; using i64 = std::int64_t;

// D24P01-P03: Aryabhata GCD, Kuttaka (Extended GCD) & modular inverse
inline i64 aryabhata_gcd(i64 a, i64 b) {
  if (a < 0) a = -a;
  if (b < 0) b = -b;
  while (b != 0) { i64 t = a % b; a = b; b = t; }
  return a;
}
struct KuttakaRes { i64 g=0, x=0, y=0; };
inline KuttakaRes aryabhata_kuttaka(i64 a, i64 b) {
  i64 old_r = a, r = b, old_s = 1, s = 0, old_t = 0, t = 1;
  while (r != 0) {
    i64 q = old_r / r;
    i64 nr = old_r - q * r; old_r = r; r = nr;
    i64 ns = old_s - q * s; old_s = s; s = ns;
    i64 nt = old_t - q * t; old_t = t; t = nt;
  }
  return {old_r, old_s, old_t};
}
inline i64 kuttaka_mod_inv(i64 a, i64 m) {
  if (m <= 1) return 0;
  KuttakaRes k = aryabhata_kuttaka(a % m, m);
  if (k.g != 1) return 0;
  i64 r = k.x % m;
  return r < 0 ? (r + m) : r;
}
// D24P04-P06: Pingala binary exponentiation, Meru-Prastara binomial & Brahmagupta Bhavana
inline u64 pingala_mod_pow(u64 base, u64 exp, u64 mod) {
  if (mod <= 1ull) return 0ull;
  u64 res = 1ull; base %= mod;
  while (exp > 0ull) {
    if (exp & 1ull) res = (res * base) % mod;
    base = (base * base) % mod;
    exp >>= 1;
  }
  return res;
}
inline u64 pingala_meru_binom(u32 n, u32 k) {
  if (k > n) return 0ull;
  if (k > n - k) k = n - k;
  u64 res = 1ull;
  for (u32 i = 1u; i <= k; ++i) res = (res * u64(n - k + i)) / u64(i);
  return res;
}
inline void brahmagupta_bhavana(i64 a, i64 b, i64 c, i64 d, i64 N, i64& ox, i64& oy) {
  ox = a * c + N * b * d;
  oy = a * d + b * c;
}
// D24P07-P10: Primality & Euler totient
inline bool is_prime_u64(u64 n) {
  if (n < 2ull) return false;
  if (n % 2ull == 0ull) return n == 2ull;
  for (u64 d = 3ull; d * d <= n; d += 2ull) if (n % d == 0ull) return false;
  return true;
}
inline u64 euler_totient(u64 n) {
  if (n == 0ull) return 0ull;
  u64 res = n, m = n;
  for (u64 p = 2ull; p * p <= m; ++p) {
    if (m % p == 0ull) {
      while (m % p == 0ull) m /= p;
      res -= res / p;
    }
  }
  if (m > 1ull) res -= res / m;
  return res;
}
} // namespace tr::d24
