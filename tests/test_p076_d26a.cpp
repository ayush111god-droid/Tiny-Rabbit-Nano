#include <cstdio>
#include <cmath>
#include "d26_learn_a2.hpp"
using namespace tr::d26;

int main() {
  int pass = 0;
  DistillConfig ok{2.f, 0.7f, 1e-4f, 8u, 2u}, bad{0.f, 0.7f, 1e-4f, 8u, 2u};
  if (distill_cfg_valid(ok) && !distill_cfg_valid(bad)) ++pass;

  float p0=0.f, p1=0.f;
  softmax_temp_2(2.f, 2.f, 2.f, p0, p1);
  if (std::fabs(p0 - 0.5f) < 1e-5f && std::fabs(p1 - 0.5f) < 1e-5f) ++pass;

  if (std::fabs(kl_div_2(0.5f, 0.5f, 0.5f, 0.5f)) < 1e-5f &&
      kl_div_2(0.9f, 0.1f, 0.5f, 0.5f) > 0.3f) ++pass;

  if (std::fabs(kd_total_loss(0.25f, 1.0f, 0.5f, 2.f) - 1.0f) < 1e-5f) ++pass;

  if (bitnet_ternary_quant(0.7f, 1.f) == 1 && bitnet_ternary_quant(-0.7f, 1.f) == -1 &&
      bitnet_ternary_quant(0.1f, 1.f) == 0 && lora_param_count(512u, 512u, 8u) == 8192ull) ++pass;

  if (std::fabs(cosine_lr_schedule(1e-3f, 1e-4f, 0u, 100u) - 1e-3f) < 1e-6f &&
      std::fabs(cosine_lr_schedule(1e-3f, 1e-4f, 100u, 100u) - 1e-4f) < 1e-6f) ++pass;

  DistillBatch8 b;
  b.add({1u, 0x11u, 800u, 24u, 1u}); b.add({2u, 0x22u, 900u, 25u, 1u});
  if (b.count == 2u && b.mean_quality_pm() == 850u && b.verified_count() == 2u) ++pass;

  if (std::fabs(ewc_penalty_step(2.f, 1.5f, 1.0f, 4.f) - 1.0f) < 1e-5f &&
      titans_surprise_gate(0.8f, 0.5f) && !titans_surprise_gate(0.2f, 0.5f)) ++pass;

  if (gluttony_teacher_weight(3u, 0.8f) > gluttony_teacher_weight(1u, 0.8f) &&
      pramana_sample_accept(800u, true, true) && !pramana_sample_accept(600u, true, true)) ++pass;

  if (learn_a_self_check()) ++pass;

  std::printf("Phase 076 (D26-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
