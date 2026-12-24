#include <cstdio>
#include "g04_termux_lora_trainer.hpp"
using namespace tr::gluttony;
int main() {
  int pass = 0;
  LoraConfig cfg{512u, 512u, 8u, 16u, 12u};
  if (cfg.valid() && cfg.trainable_params() == 98304ULL && cfg.fp16_bytes() == 196608ULL) ++pass;
  if (cfg.scale() > 1.99f && cfg.scale() < 2.01f) ++pass;
  LoraConfig bad_r{512u, 512u, 32u, 16u, 12u};
  if (!bad_r.valid()) ++pass;
  const float f[3]={1.0f, 2.0f, 3.0f}, th[3]={2.0f, 2.0f, 2.0f}, ts[3]={1.0f, 1.0f, 1.0f};
  float p = ewc_penalty(2.0f, f, th, ts, 3u);
  if (p > 5.99f && p < 6.01f) ++pass;
  if (ewc_penalty(2.0f, f, ts, ts, 3u) == 0.0f) ++pass;
  if (termux_thermal_policy(37000, 75u, false) == ThermalAction::RUN_FULL) ++pass;
  if (termux_thermal_policy(42000, 75u, false) == ThermalAction::THROTTLE_HALF) ++pass;
  if (termux_thermal_policy(37000, 25u, false) == ThermalAction::THROTTLE_HALF) ++pass;
  if (termux_thermal_policy(45001, 80u, false) == ThermalAction::CHECKPOINT_PAUSE &&
      termux_thermal_policy(35000, 19u, false) == ThermalAction::CHECKPOINT_PAUSE &&
      termux_thermal_policy(35000, 90u, true) == ThermalAction::CHECKPOINT_PAUSE) ++pass;
  auto ck = make_lora_ckpt(1200u, 4u, 1180u, 0x9988u);
  if (lora_ckpt_valid(ck)) ++pass;
  ck.val_loss_milli = 100u;
  if (!lora_ckpt_valid(ck)) ++pass;
  if (g04_self_check()) ++pass;
  std::printf("Phase 103 (GLUTTONY G04 Termux LoRA) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
