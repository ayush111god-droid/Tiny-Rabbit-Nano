#pragma once
#include <cstdint>
#include "g03_bitnet_b158_packer.hpp"
namespace tr::gluttony {
// Phase 103 (G04): Termux aarch64 LoRA + EWC Forgetting Guard + 45C Thermal Controller
struct LoraConfig {
  u16 d_in=0, d_out=0; u8 rank=8u, alpha=16u, n_layers=12u;
  bool valid() const { return d_in >= 64u && d_out >= 64u && rank >= 4u && rank <= 16u && n_layers >= 1u; }
  u64 trainable_params() const { return u64(n_layers) * u64(rank) * u64(u32(d_in) + u32(d_out)); }
  u64 fp16_bytes() const { return trainable_params() * 2ULL; }
  float scale() const { return rank ? float(alpha) / float(rank) : 0.0f; }
};
inline float ewc_penalty(float lambda, const float* fisher, const float* theta,
                         const float* theta_star, u32 n) {
  if (!fisher || !theta || !theta_star || n == 0u || lambda <= 0.0f) return 0.0f;
  float sum = 0.0f;
  for (u32 i = 0u; i < n; ++i) {
    float d = theta[i] - theta_star[i];
    sum += fisher[i] * d * d;
  }
  return 0.5f * lambda * sum;
}
enum class ThermalAction : u8 { RUN_FULL=0, THROTTLE_HALF=1, CHECKPOINT_PAUSE=2 };
inline ThermalAction termux_thermal_policy(i32 temp_mc, u8 batt_pct, bool gpio4_stop) {
  if (gpio4_stop || temp_mc > 45000 || batt_pct < 20u) return ThermalAction::CHECKPOINT_PAUSE;
  if (temp_mc >= 41000 || batt_pct < 30u) return ThermalAction::THROTTLE_HALF;
  return ThermalAction::RUN_FULL;
}
struct LoraCheckpoint {
  u32 magic=0, step=0; u8 teacher_id=0; u16 val_loss_milli=0; u32 state_hash=0, crc=0;
};
inline u32 lora_ckpt_crc(const LoraCheckpoint& c) {
  return c.magic ^ c.step ^ u32(c.teacher_id) ^ (u32(c.val_loss_milli) << 16) ^ c.state_hash;
}
inline LoraCheckpoint make_lora_ckpt(u32 step, u8 teacher_id, u16 val_loss_milli, u32 state_hash) {
  LoraCheckpoint c{0x41524F4Cu, step, teacher_id, val_loss_milli, state_hash, 0u};
  c.crc = lora_ckpt_crc(c); return c;
}
inline bool lora_ckpt_valid(const LoraCheckpoint& c) {
  return c.magic == 0x41524F4Cu && c.teacher_id >= 1u && c.teacher_id <= TEACHER_COUNT &&
         c.state_hash != 0u && c.crc == lora_ckpt_crc(c);
}
inline bool g04_self_check() {
  LoraConfig cfg{512u, 512u, 8u, 16u, 12u};
  const float f[2]={2.0f, 4.0f}, th[2]={1.5f, 2.0f}, ts[2]={1.0f, 1.0f};
  float pen = ewc_penalty(1.0f, f, th, ts, 2u);
  auto ck = make_lora_ckpt(500u, 1u, 1420u, 0xABCDu);
  return cfg.valid() && cfg.fp16_bytes() == 196608ULL && pen > 2.24f && pen < 2.26f &&
         termux_thermal_policy(38000, 80u, false) == ThermalAction::RUN_FULL &&
         termux_thermal_policy(46000, 80u, false) == ThermalAction::CHECKPOINT_PAUSE &&
         lora_ckpt_valid(ck);
}
} // namespace tr::gluttony
