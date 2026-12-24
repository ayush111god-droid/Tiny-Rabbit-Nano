#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d27 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// D27P01-P04: Brier score, binary NLL & selective abstention rule
inline float brier_score_sample(float p, u8 y) { float d = p - float(y ? 1u : 0u); return d * d; }
inline float brier_score_batch(const float* p, const u8* y, u8 n) {
  if (n == 0u) return 0.f;
  float s = 0.f;
  for (u8 i = 0u; i < n; ++i) s += brier_score_sample(p[i], y[i]);
  return s / float(n);
}
inline float binary_nll(float p, u8 y) {
  float c = p < 1e-6f ? 1e-6f : (p > 1.f - 1e-6f ? 1.f - 1e-6f : p);
  return y ? -std::log(c) : -std::log(1.f - c);
}
inline bool should_abstain(float conf, float risk_margin, float base_thr) {
  return conf < (base_thr + risk_margin);
}
// D27P05-P10: Hallucination risk, Syadvada epistemic tier & citation grounding
inline float hallucination_risk_score(float unsupported_r, float contradict_r, float overconf_r) {
  float v = 0.5f * unsupported_r + 0.35f * contradict_r + 0.15f * overconf_r;
  return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}
inline u8 syadvada_epistemic_tier(float conf, bool conflict) {
  if (conflict) return 0u; // avaktavya / indeterminate under conflict
  if (conf >= 0.85f) return 3u;
  if (conf >= 0.60f) return 2u;
  return 1u;
}
inline u16 citation_grounding_pm(u16 grounded, u16 total) {
  return total ? u16((u64(grounded) * 1000ull) / u64(total)) : 1000u;
}
} // namespace tr::d27
