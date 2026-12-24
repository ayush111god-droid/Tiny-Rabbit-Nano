#pragma once
#include <cstdint>
#include "c05_aryabhata_chakravala.hpp"
namespace tr::refinery {
using i32 = std::int32_t;
// Chamber 06 (P0751-P0900): Madhava Kerala School Series & Q16.16 Fixed-Point
inline double ref_abs(double v) { return v < 0.0 ? -v : v; }
// P0751-P0790: Madhava-Gregory arctan(x) series & end-corrected Madhava pi
inline double madhava_atan(double x, u8 terms) {
  double sum = 0.0, xp = x, x2 = x * x;
  for (u8 k = 0u; k < terms; ++k) {
    double term = xp / double(2u * k + 1u);
    sum += (k & 1u) ? -term : term;
    xp *= x2;
  }
  return sum;
}
inline double madhava_pi_corrected(u16 n) {
  double s = 0.0;
  for (u16 k = 0u; k < n; ++k) {
    double t = 1.0 / double(2u * k + 1u);
    s += (k & 1u) ? -t : t;
  }
  double corr = double(n) / (4.0 * double(n) * double(n) + 1.0);
  s += (n & 1u) ? -corr : corr;
  return 4.0 * s;
}
// P0791-P0830: Madhava sin(x) & Bhaskara I rational sine formula (0..180 deg)
inline double madhava_sin(double x, u8 terms) {
  double sum = x, term = x, x2 = x * x;
  for (u8 k = 1u; k < terms; ++k) {
    term = -term * x2 / double((2u * k) * (2u * k + 1u));
    sum += term;
  }
  return sum;
}
inline double bhaskara1_sin_deg(double deg) {
  double p = deg * (180.0 - deg);
  return (4.0 * p) / (40500.0 - p);
}
// P0831-P0870: Q16.16 fixed-point arithmetic for ESP32 zero-FPU inference
inline i32 q16_from_f64(double v) { return i32(v * 65536.0 + (v >= 0.0 ? 0.5 : -0.5)); }
inline i32 q16_mul(i32 a, i32 b) { return i32((i64(a) * i64(b)) >> 16); }
// P0871-P0900: Chamber 06 self-check & Phase 093 combined lock
inline bool chamber06_self_check() {
  double pi = madhava_pi_corrected(50u);
  double s30 = bhaskara1_sin_deg(30.0);
  double ms = madhava_sin(0.5235987756, 6u);
  i32 q = q16_mul(q16_from_f64(1.5), q16_from_f64(2.0));
  return ref_abs(pi - 3.14159265) < 1e-5 && ref_abs(s30 - 0.5) < 0.002 &&
         ref_abs(ms - 0.5) < 1e-6 && q == q16_from_f64(3.0);
}
inline bool refinery_p093_lock() { return chamber05_self_check() && chamber06_self_check(); }
} // namespace tr::refinery
