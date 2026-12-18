#include <cstdio>
#include <cmath>
#include "d08_cpu_a2.hpp"
using namespace tr::d08;

int main() {
  int pass = 0;
  if (swar_add_4xu8_sat(0xFF801001u, 0x05902002u) == 0xFFFF3003u &&
      swar_avg_4xu8(0x0A141E28u, 0x141E2832u) == 0x0F19232Du) ++pass;

  const i8 a4[4]={2,-3,4,-5}, b4[4]={10,20,30,40};
  if (swar_dot_4xi8(a4, b4) == -120) ++pass;

  if (peasant_mul_i32(13, -17) == -221 && pingala_pow_mod(3, 13, 1000) == 323) ++pass;

  if (crt_reconstruct_2(2, 3, 3, 5) == 8 && crt_reconstruct_2(1, 5, 4, 7) == 11) ++pass;

  if (branchless_clamp(50, 0, 10) == 10 && branchless_abs(-123) == 123 &&
      ctz_u32(0x18u) == 3u && clz_u32(0x00100000u) == 11u) ++pass;

  const float va[5]={1,2,3,4,5}, vb[5]={2,2,2,2,2}; float vy[5]{1,1,1,1,1};
  axpy_f32_unroll4(2.f, va, vy, 5u);
  if (std::fabs(dot_f32_unroll4(va, vb, 5u) - 30.f) < 1e-4f && vy[4] == 11.f) ++pass;

  if (std::fabs(fast_inv_sqrt(9.f) - (1.f/3.f)) < 1e-4f &&
      std::fabs(fast_exp2_f32(3.f) - 8.f) < 0.02f) ++pass;

  const float poly[3]={1.f, 2.f, 3.f};
  if (std::fabs(fast_silu_f32(0.f)) < 1e-4f && fast_silu_f32(2.f) > 1.7f &&
      std::fabs(horner_eval(poly, 2u, 2.f) - 17.f) < 1e-4f) ++pass;

  if (div_const_u32(1234u, 0xCCCCCCCDu, 35u) == 123u &&
      bit_reverse_u8(0b10110000u) == 0b00001101u && morton_2d(3u, 1u) == 7u) ++pass;

  if (cpu_a_self_check()) ++pass;

  std::printf("Phase 022 (D08-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
