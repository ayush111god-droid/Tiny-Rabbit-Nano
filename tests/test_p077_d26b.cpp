#include <cstdio>
#include <cmath>
#include "d26_learn_b2.hpp"
using namespace tr::d26;

int main() {
  int pass = 0;
  float l_good = dpo_loss_pair(0.5f, -1.f, -3.f, -2.f, -2.f); // margin = +1.0
  float l_bad  = dpo_loss_pair(0.5f, -3.f, -1.f, -2.f, -2.f); // margin = -1.0
  if (l_good < 0.4f && l_bad > 1.2f) ++pass;

  if (std::fabs(grpo_advantage(0.9f, 0.5f, 0.2f) - 2.f) < 1e-4f) ++pass;

  if (std::fabs(grad_clip_scale(4.f, 1.f) - 0.25f) < 1e-5f &&
      std::fabs(grad_clip_scale(0.5f, 1.f) - 1.f) < 1e-5f) ++pass;

  const i32 w[5] = {1, -1, 0, 1, -1}; i32 u[5]{};
  u8 packed = bitnet_pack5_byte(w);
  bitnet_unpack5_byte(packed, u);
  if (packed < 243u && u[0]==1 && u[1]==-1 && u[2]==0 && u[3]==1 && u[4]==-1) ++pass;

  if (replay_priority_score(-0.5f, 1.f, 0.01f) > 0.5f &&
      catastrophic_forgetting_ok(0.88f, 0.90f, 0.03f) &&
      !catastrophic_forgetting_ok(0.85f, 0.90f, 0.03f)) ++pass;

  ReplayRing8 rr;
  rr.push({10u, 0.2f, 24u, 1u}); rr.push({20u, 0.9f, 25u, 2u}); rr.push({30u, 0.5f, 26u, 1u});
  if (rr.count == 3u && rr.max_priority_id() == 20u) ++pass;

  if (gluttony_sd_partition_ok(10000ull, 5000ull, GLUTTONY_SD_CAP_MB) &&
      !gluttony_sd_partition_ok(12000ull, 4000ull, GLUTTONY_SD_CAP_MB)) ++pass;

  if (curriculum_difficulty_ok(2u, 3u) && !curriculum_difficulty_ok(2u, 4u) &&
      std::fabs(ema_weight_update(1.0f, 2.0f, 0.9f) - 1.1f) < 1e-5f) ++pass;

  if (std::fabs(student_compression_ratio(14000ull, 700ull) - 20.f) < 1e-4f) ++pass;

  if (learn_b_self_check()) ++pass;

  std::printf("Phase 077 (D26-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
