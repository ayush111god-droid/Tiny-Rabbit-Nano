#pragma once
#include <cstdint>
#include <cmath>
#include "d24_math_a2.hpp"
namespace tr::d24 {
// D24P21-P24: Madhava Kerala School series for pi, sin, cos & atan
inline double madhava_pi_series(u32 terms) {
  double sum = 0.0, pow_neg3 = 1.0;
  for (u32 k = 0u; k < terms; ++k) {
    sum += pow_neg3 / double(2u * k + 1u);
    pow_neg3 /= -3.0;
  }
  return std::sqrt(12.0) * sum;
}
inline double madhava_sin(double x, u8 terms) {
  double sum = 0.0, term = x, x2 = x * x;
  for (u8 k = 0u; k < terms; ++k) {
    sum += term;
    term *= -x2 / double((2u * k + 2u) * (2u * k + 3u));
  }
  return sum;
}
inline double madhava_cos(double x, u8 terms) {
  double sum = 0.0, term = 1.0, x2 = x * x;
  for (u8 k = 0u; k < terms; ++k) {
    sum += term;
    term *= -x2 / double((2u * k + 1u) * (2u * k + 2u));
  }
  return sum;
}
inline double madhava_atan(double x, u8 terms) {
  double sum = 0.0, p = x, x2 = x * x;
  for (u8 k = 0u; k < terms; ++k) {
    sum += (k & 1u ? -p : p) / double(2u * k + 1u);
    p *= x2;
  }
  return sum;
}
// D24P25-P30: Baudhayana Sulba-Sutra sqrt(2) & triples, Horner eval & Newton sqrt
inline double sulba_sqrt2_baudhayana() { return 577.0 / 408.0; }
inline bool sulba_pythagorean_triple(u64 a, u64 b, u64 c) {
  return a > 0ull && b > 0ull && c > 0ull && (a * a + b * b == c * c);
}
inline double horner_eval(const double* c, u8 deg, double x) {
  double acc = c[deg];
  for (u8 i = deg; i > 0u; --i) acc = acc * x + c[i - 1u];
  return acc;
}
inline double newton_sqrt(double x, u8 iters) {
  if (x <= 0.0) return 0.0;
  double g = x > 1.0 ? x * 0.5 : 1.0;
  for (u8 i = 0u; i < iters; ++i) g = 0.5 * (g + x / g);
  return g;
}
} // namespace tr::d24
