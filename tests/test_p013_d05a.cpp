#include <cstdio>
#include <cmath>
#include "domains/05_quantization/parts/d05_quant_a2.hpp"
using namespace tr::d05;

int main() {
  int pass = 0;
  const float w[4] = {-0.8f, 0.1f, 0.9f, -0.2f};
  float g = absmean_scale(w, 4u);
  if (std::fabs(g - 0.5f) < 1e-4f && quantize_ternary_val(w[0], g) == -1 &&
      quantize_ternary_val(w[1], g) == 0 && quantize_ternary_val(w[2], g) == 1) ++pass;

  const i8 t5[5] = {-1, 1, 0, -1, 1}; i8 u5[5]{};
  unpack_trits_5_u8(pack_trits_5_u8(t5), u5);
  bool ok5 = true; for (int i=0; i<5; ++i) if (t5[i] != u5[i]) ok5 = false;
  if (ok5) ++pass;

  const i8 t4[4] = {1, -1, 0, 1}; i8 u4[4]{};
  unpack_trits_4_2bit(pack_trits_4_2bit(t4), u4);
  if (u4[0]==1 && u4[1]==-1 && u4[2]==0 && u4[3]==1) ++pass;

  const i8 x8[4] = {10, 20, 30, 40};
  if (ternary_dot_i8(t4, x8, 4u) == 30) ++pass;

  const float xf[4] = {1.0f, -2.0f, 0.5f, 0.0f}; i8 qx[4]{};
  float xsc = quantize_row_absmax_i8(xf, qx, 4u);
  float dq = dequantize_i32_to_f32(ternary_dot_i8(t4, qx, 4u), 0.5f, xsc);
  if (std::fabs(dq - 1.5f) < 0.05f && std::fabs(ternary_sparsity_ratio(t4, 4u) - 0.25f) < 1e-4f) ++pass;

  i8 lo=0, hi=0; unpack_i4_pair(pack_i4_pair(-7, 6), lo, hi);
  if (lo == -7 && hi == 6) ++pass;

  float vec[32], dec[32];
  for (int i=0; i<32; ++i) vec[i] = float(i - 16) * 0.1f;
  auto q4 = quantize_group_i4_sym(vec);
  dequantize_group_i4_sym(q4, dec);
  float fdot = dot_q4_f32(q4, vec), rdot = 0.f;
  for (int i=0; i<32; ++i) rdot += vec[i] * vec[i];
  if (std::fabs(fdot - rdot) / rdot < 0.08f) ++pass;

  i16 a15 = q15_from_f32(0.5f), b15 = q15_from_f32(-0.5f);
  if (std::fabs(q15_to_f32(q15_mul_sat(a15, b15)) + 0.25f) < 1e-3f) ++pass;

  if (vedic_ekadhikena_sq(85) == 7225 && vedic_ekadhikena_sq(12) == 144 &&
      quant_snr_db(vec, dec, 32u) > 15.0f) ++pass;

  if (quant_a_self_check()) ++pass;

  std::printf("Phase 013 (D05-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
