#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d26 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// D26P01-P04: Distillation config, temperature softmax, KL divergence & Hinton KD loss
struct DistillConfig { float temp=2.f, alpha_kd=0.7f, lr=1e-4f; u16 rank_lora=8u; u8 bit_width=2u; };
inline bool distill_cfg_valid(const DistillConfig& c) {
  return c.temp > 0.f && c.alpha_kd >= 0.f && c.alpha_kd <= 1.f &&
         c.lr > 0.f && c.rank_lora > 0u && c.bit_width >= 2u;
}
inline void softmax_temp_2(float z0, float z1, float T, float& p0, float& p1) {
  float inv = T > 1e-6f ? (1.f / T) : 1.f;
  float a = z0 * inv, b = z1 * inv, m = a > b ? a : b;
  float ea = std::exp(a - m), eb = std::exp(b - m), s = ea + eb;
  p0 = ea / s; p1 = eb / s;
}
inline float kl_div_2(float p0, float p1, float q0, float q1) {
  float eps = 1e-7f;
  float t0 = p0 > eps ? (p0 * std::log(p0 / (q0 > eps ? q0 : eps))) : 0.f;
  float t1 = p1 > eps ? (p1 * std::log(p1 / (q1 > eps ? q1 : eps))) : 0.f;
  return t0 + t1;
}
inline float kd_total_loss(float kl, float ce, float alpha, float T) {
  return alpha * T * T * kl + (1.f - alpha) * ce;
}
// D26P05-P10: BitNet b1.58 ternary quantization, LoRA param count & cosine LR
inline i32 bitnet_ternary_quant(float w, float scale) {
  if (scale <= 1e-6f) return 0;
  float v = w / scale;
  if (v >= 0.5f) return 1;
  if (v <= -0.5f) return -1;
  return 0;
}
inline u64 lora_param_count(u32 d_in, u32 d_out, u16 rank) {
  return u64(rank) * (u64(d_in) + u64(d_out));
}
inline float cosine_lr_schedule(float lr_max, float lr_min, u32 step, u32 total) {
  if (total == 0u || step >= total) return lr_min;
  double pi = 3.141592653589793;
  double c = 0.5 * (1.0 + std::cos(pi * double(step) / double(total)));
  return float(double(lr_min) + (double(lr_max) - double(lr_min)) * c);
}
} // namespace tr::d26
