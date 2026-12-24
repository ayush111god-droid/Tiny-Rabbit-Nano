#include <cstdio>
#include "d24_math_a2.hpp"
using namespace tr::d24;

int main() {
  int pass = 0;
  if (aryabhata_gcd(252, 105) == 21 && aryabhata_gcd(-48, 18) == 6) ++pass;

  KuttakaRes k = aryabhata_kuttaka(35, 15);
  if (k.g == 5 && (35 * k.x + 15 * k.y) == 5 && kuttaka_mod_inv(7, 26) == 15) ++pass;

  if (pingala_mod_pow(2ull, 10ull, 1000ull) == 24ull &&
      pingala_meru_binom(10u, 5u) == 252ull) ++pass;

  i64 bx=0, by=0;
  brahmagupta_bhavana(3, 1, 3, 1, 7, bx, by); // (3^2 - 7*1^2)=2 -> (16^2 - 7*6^2)=4
  if (bx == 16 && by == 6 && (bx * bx - 7 * by * by) == 4) ++pass;

  if (is_prime_u64(97ull) && !is_prime_u64(91ull) && euler_totient(36ull) == 12ull) ++pass;

  Rat64 s = rat_add(rat_make(1, 6), rat_make(1, 3));
  Rat64 p = rat_mul(rat_make(2, 3), rat_make(3, 4));
  if (rat_eq(s, rat_make(1, 2)) && rat_eq(p, rat_make(1, 2))) ++pass;

  Rat64 q = rat_div(rat_make(3, 5), rat_make(6, 5));
  if (rat_eq(q, rat_make(1, 2))) ++pass;

  i64 cr=0, cm=0;
  if (crt_pair(2, 3, 3, 5, cr, cm) && cr == 8 && cm == 15) ++pass;

  if (int_sqrt_floor(150ull) == 12ull && sieve_prime_count(100u) == 25u) ++pass;

  if (math_a_self_check()) ++pass;

  std::printf("Phase 070 (D24-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
