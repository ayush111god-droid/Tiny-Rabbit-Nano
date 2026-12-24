#pragma once
#include <cstdint>
#include <cmath>
#include "d20_reason_b1.hpp"
namespace tr::d20 {
// D20P31-P33: 4-var CNF clause counter, hypothesis elimination & binary info gain
struct Clause4 { u8 pos_mask, neg_mask; };
inline u8 sat_count_satisfied(u8 assign4, const Clause4* cls, u8 n) {
  u8 c = 0u;
  for (u8 i=0; i<n; ++i)
    if (((assign4 & cls[i].pos_mask) != 0u) || (((~assign4) & cls[i].neg_mask) != 0u)) ++c;
  return c;
}
inline u16 hypothesis_elim_mask(u16 cand_mask, u16 refuted_mask) { return u16(cand_mask & ~refuted_mask); }
inline float info_gain_binary_split(float h_before, float p_left, float h_left, float h_right) {
  float p = p_left < 0.f ? 0.f : (p_left > 1.f ? 1.f : p_left);
  float g = h_before - (p * h_left + (1.f - p) * h_right);
  return g > 0.f ? g : 0.f;
}
// D20P34-P36: Self-critique delta, CoT loop detector & multi-hop confidence attenuation
inline float self_critique_delta(float pre_sc, float post_sc) { return post_sc - pre_sc; }
inline bool reasoning_loop_detected(const u32* hashes, u8 n) {
  for (u8 i=0; i<n; ++i)
    for (u8 j=u8(i+1u); j<n; ++j) if (hashes[i] == hashes[j]) return true;
  return false;
}
inline float multi_hop_attenuation(float base_conf, u8 hops, float decay=0.92f) {
  return base_conf * std::pow(decay, float(hops));
}
// D20P37-P40: Symbolic delegation gate, SLA check, digest & D20-B self-check
inline bool symbolic_tool_delegate(bool exact_math, bool needs_sat, float neural_conf) {
  return exact_math || needs_sat || (neural_conf < 0.65f);
}
inline bool reasoning_sla_ok(u32 elapsed_ms, u32 sla_ms) { return elapsed_ms <= sla_ms; }
inline u32 reason20_b_digest(u16 rem_hyp, u32 sat_cnt) {
  return (u32(rem_hyp) * 2654435761u) ^ (sat_cnt * 2246822519u);
}
inline bool reason20_b_self_check() {
  CausalGraph4 cg; cg.add_edge(0u, 1u); cg.add_edge(1u, 2u);
  bool p1 = cg.has_path(0u, 2u);
  cg.do_cut_incoming(1u);
  return p1 && !cg.has_path(0u, 2u) && nyaya_anvaya_vyatireka(true, true) &&
         hypothesis_elim_mask(0b1111u, 0b0101u) == 0b1010u &&
         symbolic_tool_delegate(true, false, 0.99f);
}
} // namespace tr::d20
