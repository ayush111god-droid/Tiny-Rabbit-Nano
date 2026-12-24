#pragma once
#include <cstdint>
#include <cmath>
#include "d27_eval_a2.hpp"
namespace tr::d27 {
// D27P21-P24: Temperature-calibrated probability, 4-bin ECE & self-refinement stop
inline float temp_calibrated_prob(float logit, float T) {
  float x = logit / (T > 1e-4f ? T : 1.f);
  return 1.f / (1.f + std::exp(-x));
}
struct CalibBin4 { u16 cnt[4]{}; float conf_sum[4]{}, acc_sum[4]{}; };
inline void calib_bin_add(CalibBin4& b, float conf, u8 correct) {
  u8 idx = conf < 0.25f ? 0u : (conf < 0.50f ? 1u : (conf < 0.75f ? 2u : 3u));
  ++b.cnt[idx]; b.conf_sum[idx] += conf; b.acc_sum[idx] += float(correct ? 1u : 0u);
}
inline float calib_ece_4(const CalibBin4& b) {
  u32 tot = 0u; for (u8 i = 0u; i < 4u; ++i) tot += b.cnt[i];
  if (tot == 0u) return 0.f;
  float ece = 0.f;
  for (u8 i = 0u; i < 4u; ++i) if (b.cnt[i]) {
    float mc = b.conf_sum[i] / float(b.cnt[i]);
    float ma = b.acc_sum[i] / float(b.cnt[i]);
    ece += (float(b.cnt[i]) / float(tot)) * std::fabs(mc - ma);
  }
  return ece;
}
inline bool self_refine_should_stop(float prev_s, float cur_s, float min_gain, u8 iter, u8 max_iter) {
  return iter >= max_iter || (cur_s - prev_s) < min_gain;
}
// D27P25-P30: Pairwise Elo delta, F1 score & Hetvabhasa fallacy flags
inline float elo_rating_delta(float ra, float rb, float score_a, float k) {
  float exp_a = 1.f / (1.f + std::pow(10.f, (rb - ra) / 400.f));
  return k * (score_a - exp_a);
}
inline float f1_score_counts(u32 tp, u32 fp, u32 fn) {
  u32 denom = 2u * tp + fp + fn;
  return denom ? (2.f * float(tp) / float(denom)) : 0.f;
}
inline bool hetvabhasa_self_clean(u8 fallacy_mask) { return fallacy_mask == 0u; }
} // namespace tr::d27
