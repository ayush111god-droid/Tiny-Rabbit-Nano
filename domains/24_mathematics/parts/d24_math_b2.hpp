#pragma once
#include <cstdint>
#include <cmath>
#include "d24_math_b1.hpp"
namespace tr::d24 {
// D24P31-P34: 2x2 linear solver & 3D vector dot/cross products
struct Mat2 { double a=1, b=0, c=0, d=1; };
inline double mat2_det(const Mat2& m) { return m.a * m.d - m.b * m.c; }
inline bool mat2_solve(const Mat2& m, double y0, double y1, double& x0, double& x1) {
  double det = mat2_det(m);
  if (std::fabs(det) < 1e-12) return false;
  x0 = (y0 * m.d - m.b * y1) / det;
  x1 = (m.a * y1 - y0 * m.c) / det;
  return true;
}
inline double vec3_dot(const double a[3], const double b[3]) {
  return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
}
inline void vec3_cross(const double a[3], const double b[3], double out[3]) {
  out[0] = a[1]*b[2] - a[2]*b[1];
  out[1] = a[2]*b[0] - a[0]*b[2];
  out[2] = a[0]*b[1] - a[1]*b[0];
}
// D24P35-P38: Simpson 1/3 quadrature, central diff & Bhaskara I rational sine
inline double simpson_quadrature(double fa, double fm, double fb, double a, double b) {
  return ((b - a) / 6.0) * (fa + 4.0 * fm + fb);
}
inline double central_diff_deriv(double fp, double fm, double h) {
  return std::fabs(h) > 1e-12 ? ((fp - fm) / (2.0 * h)) : 0.0;
}
inline double bhaskara_sin_approx(double deg) {
  double p = deg * (180.0 - deg);
  return (4.0 * p) / (40500.0 - p);
}
// D24P39-P40: D24-B self-check
inline bool math_b_self_check() {
  return std::fabs(madhava_pi_series(21u) - 3.14159265358979) < 1e-9 &&
         sulba_pythagorean_triple(3ull, 4ull, 5ull) &&
         std::fabs(bhaskara_sin_approx(30.0) - 0.5) < 0.002;
}
} // namespace tr::d24
