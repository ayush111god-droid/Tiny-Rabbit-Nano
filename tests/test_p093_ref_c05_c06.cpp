#include <cstdio>
#include "c06_madhava_series.hpp"
using namespace tr::refinery;
int main() {
  int pass = 0;
  i64 x = 0, y = 0;
  if (kuttaka_gcd_ext(99, 78, x, y) == 3 && 99 * x + 78 * y == 3) ++pass;
  if (kuttaka_mod_inv(7, 26) == 15 && kuttaka_mod_inv(2, 4) == 0) ++pass;
  if (aryabhata_isqrt(0u) == 0u && aryabhata_isqrt(65536u) == 256u && aryabhata_isqrt(255u) == 15u) ++pass;
  PellTriple a{3, 1, 2}, b{3, 1, 2};
  auto c = bhavana_compose(a, b, 7);
  if (pell_holds(c, 7) && c.x == 16 && c.y == 6 && c.k == 4) ++pass;
  if (pell_holds(PellTriple{1766319049LL, 226153980LL, 1}, 61)) ++pass; // Bhaskara II D=61!
  if (ref_abs(madhava_atan(0.5, 12u) - 0.463647609) < 1e-6) ++pass;
  if (ref_abs(madhava_pi_corrected(100u) - 3.1415926535) < 1e-6) ++pass;
  if (ref_abs(madhava_sin(1.5707963268, 8u) - 1.0) < 1e-7) ++pass;
  if (ref_abs(bhaskara1_sin_deg(90.0) - 1.0) < 1e-6 && ref_abs(bhaskara1_sin_deg(30.0) - 0.5) < 0.002) ++pass;
  if (q16_mul(q16_from_f64(2.5), q16_from_f64(4.0)) == q16_from_f64(10.0)) ++pass;
  if (chamber05_self_check() && chamber06_self_check()) ++pass;
  if (refinery_p093_lock()) ++pass;
  std::printf("Phase 093 (Refinery C05-C06) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
