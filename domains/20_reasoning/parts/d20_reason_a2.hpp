#pragma once
#include <cstdint>
#include "d20_reason_a1.hpp"
namespace tr::d20 {
// D20P11-P13: Multi-agent debate judge, backtrack trigger & decomposition gain
struct DebateRound { float pro_sc=0.f, con_sc=0.f; u8 pro_ev=0, con_ev=0; };
inline u8 debate_winner(const DebateRound& r) {
  float p = r.pro_sc + 0.05f * float(r.pro_ev), c = r.con_sc + 0.05f * float(r.con_ev);
  if (p > c + 0.02f) return 1u;
  if (c > p + 0.02f) return 2u;
  return 0u;
}
inline bool backtrack_needed(float cur_v, float best_v, u8 stall_steps) {
  return stall_steps >= 2u || (best_v - cur_v) > 0.30f;
}
inline bool decomposition_gain(u32 whole_cost, u32 sum_sub, u32 merge_cost) {
  return (sum_sub + merge_cost) < whole_cost;
}
// D20P14-P17: Modus ponens/tollens, abductive selector, falsification & analogy transfer
inline bool modus_ponens(bool p, bool p_imp_q) { return p && p_imp_q; }
inline bool modus_tollens_not_p(bool not_q, bool p_imp_q) { return not_q && p_imp_q; }
inline int abductive_best_idx(const float* prior, const float* lk, const float* comp, u8 n) {
  int best = -1; float bs = -1.f;
  for (u8 i=0; i<n; ++i) {
    float s = (prior[i] * lk[i]) / (comp[i] > 0.1f ? comp[i] : 0.1f);
    if (best < 0 || s > bs) { bs = s; best = int(i); }
  }
  return best;
}
inline bool counterexample_refutes(bool univ_claim, u32 counterexamples) {
  return univ_claim && counterexamples > 0u;
}
inline float analogical_transfer_conf(float struct_sim, float domain_gap) {
  float g = domain_gap < 0.f ? 0.f : (domain_gap > 1.f ? 1.f : domain_gap);
  return struct_sim * (1.f - 0.5f * g);
}
// D20P18-P20: Early-exit consensus, "TRR2" header & D20-A self-check
inline bool cot_early_exit(float prm_sc, u8 agree, u8 total) {
  return prm_sc >= 0.85f && total >= 3u && (u32(agree) * 100u >= u32(total) * 75u);
}
struct Reason20HeaderA { u32 magic, ver, node_count, checksum; };
inline Reason20HeaderA make_r20_header(u32 nodes) {
  return Reason20HeaderA{0x32525254u, 1u, nodes, nodes ^ 0x7F4A7C15u};
}
inline bool reason20_a_self_check() {
  ThoughtTree16 tt; int r = tt.add_root(1u, 0.6f); tt.expand(u16(r), 2u, 0.9f);
  return tt.best_open_idx() == 1 && panchavayava_valid(true,true,true,true,true) &&
         hetvabhasa_flags(false,false,false) == 0u && make_r20_header(2u).magic == 0x32525254u;
}
} // namespace tr::d20
