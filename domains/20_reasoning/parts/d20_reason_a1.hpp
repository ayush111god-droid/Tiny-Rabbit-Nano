#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d20 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D20P01-P02: 16-node Tree-of-Thoughts search tree with expansion & floor pruning
struct ThoughtNode { u16 id=0, parent=0; u8 depth=0, status=0; float val=0.f; u32 hash=0; };
struct ThoughtTree16 {
  ThoughtNode n[16]{}; u8 count=0;
  int add_root(u32 h, float v) {
    if (count >= 16u) return -1;
    n[count] = {u16(count), 0xFFFFu, 0u, 0u, v, h}; return int(count++);
  }
  int expand(u16 par, u32 h, float v) {
    if (count >= 16u || par >= count) return -1;
    n[count] = {u16(count), par, u8(n[par].depth + 1u), 0u, v, h}; return int(count++);
  }
  int best_open_idx() const {
    int best = -1; float bv = -1e9f;
    for (u8 i=0; i<count; ++i) if (n[i].status == 0u && (best < 0 || n[i].val > bv)) { bv = n[i].val; best = int(i); }
    return best;
  }
  u8 prune_below(float floor_v) {
    u8 p = 0u; for (u8 i=0; i<count; ++i) if (n[i].status == 0u && n[i].val < floor_v) { n[i].status = 2u; ++p; }
    return p;
  }
};
// D20P03-P06: CoT step confidence, PRM geometric mean, weighted self-consistency & beam gate
inline float cot_step_confidence(float prob_01, bool sym_ok) {
  float c = prob_01 < 0.f ? 0.f : (prob_01 > 1.f ? 1.f : prob_01);
  return sym_ok ? (0.5f + 0.5f * c) : (0.5f * c);
}
inline float prm_geom_mean(const float* sc, u32 n) {
  if (!n) return 0.f;
  float ls = 0.f;
  for (u32 i=0u; i<n; ++i) ls += std::log(sc[i] > 1e-6f ? sc[i] : 1e-6f);
  return std::exp(ls / float(n));
}
inline float self_consistency_weighted_vote(const u32* ans, const float* w, u8 n, u32& best_ans) {
  best_ans = 0u; float best_w = 0.f, total_w = 0.f;
  for (u8 i=0; i<n; ++i) total_w += w[i];
  for (u8 i=0; i<n; ++i) {
    float acc = 0.f;
    for (u8 j=0; j<n; ++j) if (ans[j] == ans[i]) acc += w[j];
    if (acc > best_w) { best_w = acc; best_ans = ans[i]; }
  }
  return total_w > 1e-6f ? (best_w / total_w) : 0.f;
}
inline bool tot_beam_keep(float val, float floor_v, u8 depth, u8 max_d) {
  return depth <= max_d && val >= floor_v;
}
// D20P07-P10: Navya-Nyaya Panchavayava, Hetvabhasa flags, Syadvada & depth allocator
inline bool panchavayava_valid(bool prat, bool hetu, bool udah, bool upan, bool niga) {
  return prat && hetu && udah && upan && niga;
}
inline u8 hetvabhasa_flags(bool circ, bool contra, bool unproved) {
  return u8((circ ? 1u : 0u) | (contra ? 2u : 0u) | (unproved ? 4u : 0u));
}
inline bool syadvada_mode_valid(u8 mode) { return mode >= 1u && mode <= 7u; }
inline u8 reasoning_depth_budget(u8 complexity_1_5, u32 time_ms) {
  if (time_ms < 100u || complexity_1_5 <= 1u) return 1u;
  if (time_ms < 400u) return complexity_1_5 < 3u ? complexity_1_5 : 3u;
  return complexity_1_5 > 5u ? 5u : complexity_1_5;
}
} // namespace tr::d20
