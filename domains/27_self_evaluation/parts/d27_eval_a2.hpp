#pragma once
#include <cstdint>
#include "d27_eval_a1.hpp"
namespace tr::d27 {
// D27P11-P14: 8-criterion self-critique rubric
struct RubricItem { u16 id=0; u8 weight=1, score_0_10=0, mandatory=0; };
struct CritiqueRubric8 {
  RubricItem it[8]{}; u8 count=0;
  bool add(const RubricItem& r) { if (count >= 8u || r.score_0_10 > 10u) return false; it[count++] = r; return true; }
  u16 weighted_score_pm() const {
    u32 num = 0u, den = 0u;
    for (u8 i = 0u; i < count; ++i) { num += u32(it[i].weight) * u32(it[i].score_0_10); den += u32(it[i].weight) * 10u; }
    return den ? u16((u64(num) * 1000ull) / u64(den)) : 0u;
  }
  bool all_mandatory_passed(u8 min_s) const {
    for (u8 i = 0u; i < count; ++i) if (it[i].mandatory && it[i].score_0_10 < min_s) return false;
    return true;
  }
};
// D27P15-P18: Self-consistency agreement, overconfidence gap & Pramana evidence grade
inline float self_consistency_agreement(u8 mode_votes, u8 total_votes) {
  return total_votes ? (float(mode_votes) / float(total_votes)) : 0.f;
}
inline float overconfidence_gap(float mean_conf, float actual_acc) { return mean_conf - actual_acc; }
inline u8 pramana_evidence_grade(bool primary_src, bool cross_checked, bool conflict_free) {
  if (!primary_src || !conflict_free) return 0u;
  return cross_checked ? 3u : 2u;
}
// D27P19-P20: D27-A self-check
inline bool eval_a_self_check() {
  CritiqueRubric8 r;
  r.add({1u, 2u, 9u, 1u}); r.add({2u, 1u, 8u, 0u});
  return r.all_mandatory_passed(7u) && r.weighted_score_pm() >= 850u &&
         syadvada_epistemic_tier(0.9f, true) == 0u && syadvada_epistemic_tier(0.9f, false) == 3u;
}
} // namespace tr::d27
