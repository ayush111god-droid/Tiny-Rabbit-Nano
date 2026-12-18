#include <cstdio>
#include <cmath>
#include "d08_cpu_c2.hpp"
using namespace tr::d08;

int main() {
  int pass = 0;
  if (flush_denormal(1e-35f) == 0.f && flush_denormal(1e-5f) == 1e-5f) ++pass;

  i16 s0 = madhava_sin_q15(0.5f), c0 = madhava_cos_q15(0.5f);
  if (std::fabs(float(s0)/32767.f - std::sin(0.5f)) < 0.002f &&
      std::fabs(float(c0)/32767.f - std::cos(0.5f)) < 0.002f) ++pass;

  if (sat_add_i16(30000, 10000) == 32767 && sat_sub_i16(-30000, 10000) == -32768 &&
      sat_mac_i32(2000000000, 100000, 100000) == 2147483647) ++pass;

  if (is_pow2(64u) && !is_pow2(63u) && next_pow2(33u) == 64u) ++pass;

  if (std::fabs(fast_tanh_f32(0.f)) < 1e-4f && std::fabs(fast_tanh_f32(1.f) - std::tanh(1.f)) < 0.02f &&
      std::fabs(fast_sigmoid_f32(0.f) - 0.5f) < 1e-4f) ++pass;

  if (std::fabs(cpu_ipc(2000u, 1000u) - 2.f) < 1e-4f &&
      std::fabs(branch_penalty_ns(10u, 15u, 2.f) - 75.f) < 1e-4f) ++pass;

  float v[4]={9.f, -2.f, 5.f, 1.f}; sort4_net_f32(v);
  if (v[0]==-2.f && v[1]==1.f && v[2]==5.f && v[3]==9.f && median3_f32(9.f, 2.f, 5.f) == 5.f) ++pass;

  if (gray_decode(gray_encode(42u)) == 42u && rotr32(rotl32(0x12345678u, 7u), 7u) == 0x12345678u) ++pass;

  if (std::fabs(cpu_energy_nj(500.f, 10.f) - 5000.f) < 1e-4f &&
      unroll_factor_for_regs(32u) == 4u && unroll_factor_for_regs(8u) == 2u &&
      check_cpu_health(60.f, 4u, 8u, 1.5f, false) == CpuOptHealth::OK &&
      check_cpu_health(85.f, 4u, 8u, 1.5f, false) == CpuOptHealth::THERMAL_CAP) ++pass;

  if (domain08_full_lock() == 60u) ++pass;

  std::printf("Phase 024 (D08-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
