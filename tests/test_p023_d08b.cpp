#include <cstdio>
#include "d08_cpu_b2.hpp"
using namespace tr::d08;
int main() {
  int pass = 0;
  if (swar_add_u8x4(0x05040302u, 0x01020304u) == 0x06060606u) ++pass;
  if (fast_popcnt32(0u) == 0u && fast_popcnt32(0xFFFFFFFFu) == 32u) ++pass;
  if (peasant_mul_u32(25u, 40u) == 1000u && peasant_mul_u32(7u, 0u) == 0u) ++pass;
  const std::int8_t a[5]={1,2,3,4,5}, b[5]={1,1,1,1,1};
  if (unrolled_dot_i8(a, b, 5u) == 15) ++pass;
  if (align_cache32(0u) == 0u && align_cache32(32u) == 32u && align_cache32(33u) == 64u) ++pass;
  if (branchless_clamp_i32(-200, -128, 127) == -128 && branchless_clamp_i32(50, -128, 127) == 50) ++pass;
  if (cpu_a_self_check()) ++pass;
  if (cpu_b_self_check()) ++pass;
  std::printf("Phase 023 (D08-B) tests: %d/8 passed\n", pass);
  return (pass == 8) ? 0 : 1;
}
