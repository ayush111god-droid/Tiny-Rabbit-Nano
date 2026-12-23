#pragma once
#include <cstdint>
#include <cmath>
#include "d15_reason_b1.hpp"
namespace tr::d15 {
// D15P31-P33: STRIPS symbolic planner step, tool-call ROI & contradiction bits
inline bool strips_can_apply(u32 state, u32 pre_mask) { return (state & pre_mask) == pre_mask; }
inline u32 strips_apply(u32 state, u32 add_mask, u32 del_mask) { return (state & ~del_mask) | add_mask; }
inline bool tool_call_worth_it(float expected_gain, float tool_cost) { return expected_gain > tool_cost; }
inline bool has_logical_contradiction(u32 pos_mask, u32 neg_mask) { return (pos_mask & neg_mask) != 0u; }
// D15P34-P35: Pingala Meru-Prastara C(n,k) & Katapayadi mod-10 checksum
inline u64 pingala_comb_nk(u32 n, u32 k) {
  if (k > n) return 0ull;
  if (k > n - k) k = n - k;
  u64 r = 1ull;
  for (u32 i=1; i<=k; ++i) r = (r * u64(n - k + i)) / u64(i);
  return r;
}
inline u8 katapayadi_check_digit(u32 val) {
  u32 s=0; while (val) { s += val % 10u; val /= 10u; } return u8(s % 10u);
}
// D15P36-P39: CoT budget guard, early-stop consensus, step-back trigger & accuracy
struct ReasonBudgetGuard {
  u32 cap_toks=1024, used_toks=0; u16 cap_steps=16, used_steps=0;
  bool consume(u32 toks) {
    if (used_toks+toks>cap_toks || used_steps>=cap_steps) return false;
    used_toks+=toks; ++used_steps; return true;
  }
};
inline bool vote_early_stop(u32 top_cnt, u32 total_samples) {
  return total_samples >= 4u && (top_cnt * 100u) >= (total_samples * 75u);
}
inline bool should_step_back(u8 consecutive_fails) { return consecutive_fails >= 2u; }
inline u32 reason_accuracy_pm(u32 passed, u32 total) { return total ? (passed * 1000u) / total : 1000u; }
// D15P40: Domain 15-B self-check
inline bool reason_b_self_check() {
  const float sc[3]={0.9f, 0.7f, 0.95f};
  return std::fabs(prm_min_score(sc, 3u) - 0.7f) < 1e-4f &&
         std::fabs(sulba_sqrt2_rational() - 1.4142157f) < 1e-5f &&
         sulba_pythagorean_ok(3, 4, 5) && pingala_comb_nk(10u, 3u) == 120ull &&
         strips_can_apply(0b110u, 0b100u);
}
} // namespace tr::d15
