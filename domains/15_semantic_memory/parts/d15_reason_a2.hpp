#pragma once
#include <cstdint>
#include <cmath>
#include "d15_reason_a1.hpp"
namespace tr::d15 {
// D15P11-P12: Pramana reasoning gate & 16-token constrained grammar bitmask
inline bool pramana_step_valid(bool has_obs, bool has_deduction, u8 fallacy_code) {
  return (has_obs || has_deduction) && fallacy_code == 0u;
}
struct ConstraintMask16 {
  u16 mask=0xFFFFu;
  void forbid(u8 tok) { if (tok<16u) mask &= u16(~(1u<<tok)); }
  void allow_only(u16 m) { mask = m; }
  bool is_allowed(u8 tok) const { return tok<16u && ((mask & (1u<<tok)) != 0u); }
  u8 count() const { u8 c=0; for (u8 i=0;i<16;++i) if (mask&(1u<<i)) ++c; return c; }
};
// D15P13-P14: 8-subgoal planner & System-1 vs System-2 reasoning mode router
struct GoalDecomp8 {
  u8 total=0, done_mask=0;
  bool add_goal() { if (total>=8u) return false; ++total; return true; }
  void mark_done(u8 i) { if (i<total) done_mask |= u8(1u<<i); }
  u32 progress_pm() const {
    if (!total) return 1000u;
    u32 c=0; for (u8 i=0;i<total;++i) if (done_mask&(1u<<i)) ++c;
    return (c * 1000u) / total;
  }
  bool all_done() const { return total>0u && done_mask == u8((1u<<total)-1u); }
};
enum class ThinkMode : u8 { SYSTEM1_FAST=0, SYSTEM2_TOT=1 };
inline ThinkMode select_think_mode(float complexity, u32 budget_ms, u32 min_tot_ms=250u) {
  return (complexity >= 0.6f && budget_ms >= min_tot_ms) ? ThinkMode::SYSTEM2_TOT : ThinkMode::SYSTEM1_FAST;
}
// D15P15-P18: Chakravala Pell invariant, counterfactual flip, calibration & pruner
inline bool chakravala_pell_ok(int64_t x, int64_t y, int64_t D, int64_t k) {
  return (x * x - D * y * y) == k;
}
inline bool is_causal_premise(bool orig_out, bool flipped_out) { return orig_out != flipped_out; }
inline float calibrate_conf(float p, float gamma=0.8f) {
  float c = p<1e-4f?1e-4f:(p>0.9999f?0.9999f:p);
  float a = std::pow(c, gamma), b = std::pow(1.f - c, gamma);
  return a / (a + b);
}
inline bool tot_should_prune(float upper_bound, float incumbent_best) { return upper_bound < incumbent_best; }
// D15P19-P20: "TRRN" 16B reasoning trace header & D15-A self-check
struct ReasonTraceHdr {
  u32 magic=0x4E525254u; u16 ver=1, depth=0; u32 steps=0, crc=0;
  bool valid() const { return magic==0x4E525254u && ver>=1u; }
};
inline bool reason_a_self_check() {
  ReasonTraceHdr hdr; hdr.depth=4u; hdr.steps=12u;
  return mod_inv_kuttaka(3, 11) == 4 && chakravala_pell_ok(17, 6, 8, 1) &&
         sat_eval_clause3(0b001u, 1, -2, 3) && panini_apavada_select(1u, 9u, true) == 9u && hdr.valid();
}
} // namespace tr::d15
