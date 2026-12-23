#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d15 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D15P01-P03: 16B reasoning step, MCTS UCT & weighted A* f-score
struct ReasonStep { u32 step_id=0, parent_id=0; u16 score_q15=0; u8 depth=0, status=0; u32 aux=0; };
inline float uct_select_score(float wins, u32 visits, u32 parent_v, float c=1.414f) {
  if (!visits) return 1e9f;
  float pv = parent_v > 1u ? float(parent_v) : 1.f;
  return (wins / float(visits)) + c * std::sqrt(std::log(pv) / float(visits));
}
inline float astar_f_score(float g, float h, float w=1.f) { return g + w * h; }
// D15P04: 3-SAT clause evaluator over 16-var assignment bitmask (lit in [-16..-1, 1..16])
inline bool sat_eval_clause3(u16 assign, int8_t l0, int8_t l1, int8_t l2) {
  int8_t ls[3]={l0,l1,l2};
  for (int i=0;i<3;++i) {
    if (ls[i]==0) continue;
    int v = (ls[i]>0 ? ls[i] : -ls[i]) - 1;
    if (v<0 || v>=16) continue;
    bool bit = ((assign & (1u<<v)) != 0u);
    if (ls[i]>0 ? bit : !bit) return true;
  }
  return false;
}
// D15P05-P06: Aryabhata Kuttaka (Extended GCD) & modular inverse
inline int64_t aryabhata_kuttaka_gcd(int64_t a, int64_t b, int64_t& x, int64_t& y) {
  if (b == 0) { x=1; y=0; return a; }
  int64_t x1=0, y1=0;
  int64_t g = aryabhata_kuttaka_gcd(b, a % b, x1, y1);
  x = y1; y = x1 - (a / b) * y1;
  return g;
}
inline int64_t mod_inv_kuttaka(int64_t a, int64_t m) {
  if (m <= 1) return 0;
  int64_t x=0, y=0;
  if (aryabhata_kuttaka_gcd(a, m, x, y) != 1) return 0;
  int64_t r = x % m; return r < 0 ? (r + m) : r;
}
// D15P07-P10: 4-beam tracker, Panini Apavada rule selector, budget & majority vote
struct BeamSearch4 {
  u32 ids[4]{}; float sc[4]{}; u8 cnt=0;
  void push(u32 id, float s) {
    if (cnt<4u) { ids[cnt]=id; sc[cnt]=s; ++cnt; return; }
    u8 mi=0; for (u8 i=1;i<4;++i) if (sc[i]<sc[mi]) mi=i;
    if (s > sc[mi]) { ids[mi]=id; sc[mi]=s; }
  }
  u32 best_id() const {
    if (!cnt) return 0u;
    u8 bi=0; for (u8 i=1;i<cnt;++i) if (sc[i]>sc[bi]) bi=i;
    return ids[bi];
  }
};
inline u32 panini_apavada_select(u32 general_id, u32 specific_id, bool specific_matches) {
  return specific_matches ? specific_id : general_id;
}
inline bool backtrack_budget_ok(u8 depth, u8 max_d, u32 nodes, u32 max_n) {
  return depth <= max_d && nodes < max_n;
}
struct VoteResult { u32 winner=0, agree_pm=0; };
inline VoteResult self_consistency_vote(const u32* ans, u32 n) {
  if (!n) return {};
  u32 best_id=ans[0], best_c=0;
  for (u32 i=0;i<n;++i) {
    u32 c=0; for (u32 j=0;j<n;++j) if (ans[j]==ans[i]) ++c;
    if (c > best_c) { best_c=c; best_id=ans[i]; }
  }
  return {best_id, (best_c * 1000u) / n};
}
} // namespace tr::d15
