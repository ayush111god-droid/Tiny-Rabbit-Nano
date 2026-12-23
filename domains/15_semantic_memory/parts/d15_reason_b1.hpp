#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d15 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D15P21-P22: PRM min-step chain verifier & exact Bayes posterior update
inline float prm_min_score(const float* step_sc, u32 n) {
  if (!n) return 0.f;
  float m = step_sc[0]; for (u32 i=1;i<n;++i) if (step_sc[i] < m) m = step_sc[i];
  return m;
}
inline float bayes_posterior(float prior, float lk_t, float lk_f) {
  float num = prior * lk_t, den = num + (1.f - prior) * lk_f;
  return den > 1e-7f ? (num / den) : prior;
}
// D15P23-P24: Baudhayana Sulba-Sutra sqrt(2)=577/408 & Pythagorean triple check
inline float sulba_sqrt2_rational() { return 577.f / 408.f; }
inline bool sulba_pythagorean_ok(u64 a, u64 b, u64 c) { return (a*a + b*b) == (c*c); }
// D15P25-P26: Test-Time Compute sample allocator & Reflexion self-critique loop
inline u8 ttc_sample_budget(float difficulty, u32 budget_ms) {
  if (budget_ms < 150u || difficulty < 0.3f) return 1u;
  if (difficulty < 0.6f || budget_ms < 400u) return 4u;
  return (difficulty >= 0.85f && budget_ms >= 1000u) ? 16u : 8u;
}
struct ReflexionLoop {
  u8 attempts=0, max_retries=3; float best_sc=0.f;
  bool should_retry(float sc, float target=0.85f) {
    if (sc > best_sc) best_sc = sc;
    if (sc >= target || attempts >= max_retries) return false;
    ++attempts; return true;
  }
};
// D15P27-P30: Unit implication, analogy score, 4-way Shannon entropy & Laghava Occam rank
inline bool implies_bool(bool p, bool q) { return !p || q; }
inline float analogy_score(bool rel_match, float role_sim) { return (rel_match ? 0.5f : 0.f) + 0.5f * role_sim; }
inline float entropy_bits_4(const float p[4]) {
  float h=0.f;
  for (int i=0;i<4;++i) if (p[i] > 1e-7f) h -= p[i] * (std::log(p[i]) / 0.69314718f);
  return h;
}
inline float laghava_abductive_rank(float prior, float lk, float complexity) {
  return (prior * lk) / (complexity > 0.1f ? complexity : 0.1f);
}
} // namespace tr::d15
