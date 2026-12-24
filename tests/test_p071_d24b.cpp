#include <cstdio>
#include <cmath>
#include "d24_math_b2.hpp"
using namespace tr::d24;

int main() {
  int pass = 0;
  if (std::fabs(madhava_pi_series(21u) - 3.14159265358979) < 1e-9) ++pass;

  if (std::fabs(madhava_sin(0.5, 8u) - std::sin(0.5)) < 1e-9 &&
      std::fabs(madhava_cos(0.5, 8u) - std::cos(0.5)) < 1e-9) ++pass;

  if (std::fabs(madhava_atan(0.5, 16u) - std::atan(0.5)) < 1e-7) ++pass;

  if (std::fabs(sulba_sqrt2_baudhayana() - std::sqrt(2.0)) < 3e-6 &&
      sulba_pythagorean_triple(5ull, 12ull, 13ull) && !sulba_pythagorean_triple(2ull, 3ull, 4ull)) ++pass;

  const double poly[3] = {2.0, -3.0, 1.0}; // 2 - 3x + x^2 = (x-1)(x-2)
  if (std::fabs(horner_eval(poly, 2u, 2.0)) < 1e-9 &&
      std::fabs(newton_sqrt(2.0, 8u) - std::sqrt(2.0)) < 1e-12) ++pass;

  double x0=0, x1=0;
  Mat2 m{2.0, 1.0, 1.0, 3.0};
  if (mat2_solve(m, 5.0, 5.0, x0, x1) && std::fabs(x0 - 2.0) < 1e-9 && std::fabs(x1 - 1.0) < 1e-9) ++pass;

  const double a[3] = {1.0, 0.0, 0.0}, b[3] = {0.0, 1.0, 0.0};
  double cr[3]{};
  vec3_cross(a, b, cr);
  if (std::fabs(vec3_dot(a, b)) < 1e-9 && std::fabs(cr[2] - 1.0) < 1e-9) ++pass;

  // Integral of x^2 on [0, 2] is 8/3 (Simpson is exact for cubics)
  if (std::fabs(simpson_quadrature(0.0, 1.0, 4.0, 0.0, 2.0) - (8.0 / 3.0)) < 1e-9 &&
      std::fabs(central_diff_deriv(1.01*1.01, 0.99*0.99, 0.01) - 2.0) < 1e-9) ++pass;

  if (std::fabs(bhaskara_sin_approx(90.0) - 1.0) < 1e-9 &&
      std::fabs(bhaskara_sin_approx(30.0) - 0.5) < 0.002) ++pass;

  if (math_b_self_check()) ++pass;

  std::printf("Phase 071 (D24-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
