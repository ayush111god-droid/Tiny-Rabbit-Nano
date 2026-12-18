#include <cstdio>
#include <cmath>
#include "domains/05_quantization/parts/d05_quant_b2.hpp"
using namespace tr::d05;

int main() {
  int pass = 0;
  if (quantize_nf4(-1.0f) == 0u && quantize_nf4(0.0f) == 7u && quantize_nf4(1.0f) == 15u) ++pass;

  float ax[32], ad[32];
  for (int i=0; i<32; ++i) ax[i] = float(i) * 0.25f;
  auto ag = quantize_group_i4_asym(ax);
  dequantize_group_i4_asym(ag, ad);
  if (quant_max_abs_err(ax, ad, 32u) < 0.3f) ++pass;

  u8 q2[4]{}; unpack_i2_quad(pack_i2_quad(0, 1, 2, 3), q2);
  if (q2[0]==0 && q2[1]==1 && q2[2]==2 && q2[3]==3) ++pass;

  float bf = bf16_to_f32(f32_to_bf16(-12.5f));
  if (std::fabs(bf + 12.5f) < 1e-4f) ++pass;

  float hv[4] = {10.f, 0.f, 0.f, 0.f};
  hadamard_4(hv);
  bool spread = (std::fabs(hv[0] - 5.f) < 1e-4f && std::fabs(hv[3] - 5.f) < 1e-4f);
  hadamard_4(hv);
  if (spread && std::fabs(hv[0] - 10.f) < 1e-4f) ++pass;

  float sq = smoothquant_scale(16.f, 4.f, 0.5f);
  if (std::fabs(sq - 2.f) < 1e-4f && awq_salience_score(2.f, 3.f) == 6.f &&
      double_quant_scale_u8(0.5f, 1.0f) == 128u) ++pass;

  const float clip_v[6] = {0.1f, -0.2f, 0.15f, -0.1f, 0.2f, 1.0f};
  if (find_mse_clip_max(clip_v, 6u) > 0.7f &&
      std::fabs(gptq_diag_update(1.0f, 0.2f, 0.5f, 0.25f) - 0.9f) < 1e-4f) ++pass;

  if (select_mixed_bits(0.9f, 0.5f) == 8u && select_mixed_bits(0.1f, 0.5f) == 2u &&
      select_mixed_bits(0.5f, 0.5f) == 4u) ++pass;

  auto ap = calibrate_asym_u8(-1.0f, 3.0f);
  float dq = dequantize_u8_asym(quantize_u8_asym(1.5f, ap), ap);
  if (std::fabs(dq - 1.5f) < 0.02f && stochastic_round_i8(2.7f, 0u) == 3 &&
      std::fabs(superblock_bpw(4.f, 16.f, 32u) - 4.5f) < 1e-4f &&
      pack_bf16_pair(0x1234u, 0x5678u) == 0x56781234u) ++pass;

  if (quant_b_self_check()) ++pass;

  std::printf("Phase 014 (D05-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
