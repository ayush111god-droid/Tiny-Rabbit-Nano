#pragma once
#include <cstdint>
#include "c04_catuskoti_syadvada.hpp"
namespace tr::refinery {
using i64 = std::int64_t;
// Chamber 05 (P0601-P0750): Aryabhata Kuttaka & Brahmagupta-Bhaskara Chakravala
// P0601-P0640: Aryabhata Kuttaka (extended GCD: a*x + b*y = gcd(a,b))
inline i64 kuttaka_gcd_ext(i64 a, i64 b, i64& x, i64& y) {
  i64 old_r = a, r = b, old_s = 1, s = 0, old_t = 0, t = 1;
  while (r != 0) {
    i64 q = old_r / r;
    i64 nr = old_r - q * r; old_r = r; r = nr;
    i64 ns = old_s - q * s; old_s = s; s = ns;
    i64 nt = old_t - q * t; old_t = t; t = nt;
  }
  x = old_s; y = old_t; return old_r;
}
inline i64 kuttaka_mod_inv(i64 a, i64 m) {
  i64 x = 0, y = 0;
  if (m <= 1 || kuttaka_gcd_ext(a, m, x, y) != 1) return 0;
  return (x % m + m) % m;
}
// P0641-P0670: Aryabhata integer square root (floor(sqrt(n)))
inline u64 aryabhata_isqrt(u64 n) {
  if (n < 2u) return n;
  u64 x = n, y = (x + 1u) >> 1u;
  while (y < x) { x = y; y = (x + n / x) >> 1u; }
  return x;
}
// P0671-P0720: Brahmagupta Bhavana composition & Chakravala Pell verifier
struct PellTriple { i64 x=0, y=0, k=0; };
inline bool pell_holds(const PellTriple& p, i64 D) { return p.x * p.x - D * p.y * p.y == p.k; }
inline PellTriple bhavana_compose(const PellTriple& a, const PellTriple& b, i64 D) {
  return PellTriple{a.x * b.x + D * a.y * b.y, a.x * b.y + a.y * b.x, a.k * b.k};
}
// P0721-P0750: Chamber 05 self-check
inline bool chamber05_self_check() {
  i64 x = 0, y = 0;
  if (kuttaka_gcd_ext(240, 46, x, y) != 2 || 240 * x + 46 * y != 2) return false;
  if (kuttaka_mod_inv(3, 11) != 4 || aryabhata_isqrt(1000000u) != 1000u) return false;
  PellTriple p{3, 1, 2}; // 3^2 - 7*1^2 = 2
  auto sq = bhavana_compose(p, p, 7); // 16^2 - 7*6^2 = 4 -> (8,3,1)
  return pell_holds(p, 7) && pell_holds(sq, 7) && pell_holds(PellTriple{8, 3, 1}, 7);
}
} // namespace tr::refinery
