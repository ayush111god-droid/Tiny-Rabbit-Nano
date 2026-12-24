#pragma once
#include <cstdint>
#include <cmath>
#include "d26_learn_a2.hpp"
namespace tr::d26 {
// D26P21-P23: DPO preference loss, GRPO advantage & L2 gradient clipping
inline float dpo_loss_pair(float beta, float logp_w, float logp_l, float ref_w, float ref_l) {
  float margin = beta * ((logp_w - logp_l) - (ref_w - ref_l));
  return margin > 20.f ? 0.f : std::log(1.f + std::exp(-margin));
}
inline float grpo_advantage(float r_i, float mean_r, float std_r) {
  return (r_i - mean_r) / (std_r + 1e-6f);
}
inline float grad_clip_scale(float grad_norm, float max_norm) {
  if (grad_norm <= max_norm || grad_norm <= 1e-6f) return 1.f;
  return max_norm / grad_norm;
}
// D26P24-P27: Exact Base-3 5-weights-per-byte BitNet packing (3^5 = 243 <= 255)
inline u8 bitnet_pack5_byte(const i32 w[5]) {
  u32 acc = 0u, mul = 1u;
  for (u8 i = 0u; i < 5u; ++i) {
    u32 d = (w[i] < 0) ? 0u : (w[i] == 0 ? 1u : 2u);
    acc += d * mul; mul *= 3u;
  }
  return u8(acc);
}
inline void bitnet_unpack5_byte(u8 packed, i32 out[5]) {
  u32 v = packed;
  for (u8 i = 0u; i < 5u; ++i) { out[i] = i32(v % 3u) - 1; v /= 3u; }
}
// D26P28-P30: Replay priority & catastrophic-forgetting retention guard
inline float replay_priority_score(float td_err, float alpha, float eps) {
  return std::pow(std::fabs(td_err) + eps, alpha);
}
inline bool catastrophic_forgetting_ok(float new_acc, float base_acc, float max_drop) {
  return (base_acc - new_acc) <= max_drop;
}
} // namespace tr::d26
