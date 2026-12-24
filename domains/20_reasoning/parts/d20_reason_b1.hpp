#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d20 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D20P21-P22: 4-variable Pearl SCM with do(X) cut & counterfactual ITE delta
struct CausalGraph4 {
  u8 adj[4]{};
  void add_edge(u8 u, u8 v) { if (u < 4u && v < 4u) adj[u] = u8(adj[u] | u8(1u << v)); }
  void do_cut_incoming(u8 x) {
    if (x >= 4u) return;
    u8 bit = u8(1u << x);
    for (u8 u=0; u<4u; ++u) adj[u] = u8(adj[u] & ~bit);
  }
  bool has_path(u8 src, u8 dst) const {
    if (src >= 4u || dst >= 4u) return false;
    u8 vis = u8(1u << src), fr = vis;
    for (u8 step=0; step<4u; ++step) {
      if (vis & u8(1u << dst)) return true;
      u8 nxt = 0u;
      for (u8 u=0; u<4u; ++u) if (fr & u8(1u << u)) nxt = u8(nxt | adj[u]);
      fr = u8(nxt & ~vis); vis = u8(vis | fr);
    }
    return (vis & u8(1u << dst)) != 0u;
  }
};
inline float counterfactual_ite(float y_fact, float y_int) { return y_int - y_fact; }
// D20P23-P26: Reasoning-MCTS PUCT, ORM+PRM reward shaping, epistemic uncertainty & escalation
inline float mcts_puct_score(float q, float prior, u32 nc, u32 np, float cpuct=1.4f) {
  return q + cpuct * prior * std::sqrt(float(np > 1u ? np : 1u)) / float(1u + nc);
}
inline float verifier_reward_shape(bool final_ok, float step_prm, u16 steps, u16 target_steps) {
  float base = (final_ok ? 0.6f : 0.f) + 0.4f * step_prm;
  float pen = (steps > target_steps) ? (0.02f * float(steps - target_steps)) : 0.f;
  return base > pen ? (base - pen) : 0.f;
}
inline float epistemic_uncertainty(float total_ent, float aleatoric_ent) {
  return total_ent > aleatoric_ent ? (total_ent - aleatoric_ent) : 0.f;
}
inline bool should_escalate_compute(float epis_unc, u32 rem_ms) { return epis_unc >= 0.35f && rem_ms >= 200u; }
// D20P27-P30: Deductive chain, Wilson lower bound, Anvaya-Vyatireka & CoT pruning check
inline bool deductive_chain_sound(const u8* step_ok, u8 n) {
  if (!n) return false;
  for (u8 i=0; i<n; ++i) if (!step_ok[i]) return false;
  return true;
}
inline float inductive_conf_lo(u32 wins, u32 n) {
  if (!n) return 0.f;
  float p = float(wins) / float(n), z = 1.96f, nf = float(n);
  float den = 1.f + (z * z) / nf;
  float cen = p + (z * z) / (2.f * nf);
  float rad = z * std::sqrt((p * (1.f - p) + (z * z) / (4.f * nf)) / nf);
  float lo = (cen - rad) / den;
  return lo > 0.f ? lo : 0.f;
}
inline bool nyaya_anvaya_vyatireka(bool present_together, bool absent_together) {
  return present_together && absent_together;
}
inline bool cot_compression_ok(u32 raw_t, u32 pruned_t, float acc_drop) {
  return pruned_t < raw_t && acc_drop <= 0.01f;
}
} // namespace tr::d20
