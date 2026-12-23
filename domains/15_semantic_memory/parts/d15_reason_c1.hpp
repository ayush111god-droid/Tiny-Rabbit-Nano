#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d15 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t; using i64=int64_t;
// D15P41-P42: Aryabhata Kuttaka (extended GCD) & 2-congruence CRT solver
inline i64 kuttaka_egcd(i64 a, i64 b, i64& x, i64& y) {
  i64 x0=1, y0=0, x1=0, y1=1;
  while (b != 0) {
    i64 q = a / b, t = a % b; a = b; b = t;
    i64 nx = x0 - q * x1, ny = y0 - q * y1;
    x0 = x1; x1 = nx; y0 = y1; y1 = ny;
  }
  x = x0; y = y0; return a;
}
inline bool kuttaka_crt2(i64 r1, i64 m1, i64 r2, i64 m2, i64& out_r, i64& out_m) {
  if (m1 <= 0 || m2 <= 0) return false;
  i64 x=0, y=0, g = kuttaka_egcd(m1, m2, x, y);
  if ((r2 - r1) % g != 0) return false;
  i64 lcm = (m1 / g) * m2;
  i64 k = ((r2 - r1) / g) * x;
  i64 r = (r1 + m1 * (k % (m2 / g))) % lcm;
  if (r < 0) r += lcm;
  out_r = r; out_m = lcm; return true;
}
// D15P43-P44: Brahmagupta-Bhaskara Chakravala Pell & Madhava Kerala pi series
inline bool chakravala_pell_ok(i64 x, i64 y, i64 D) { return (x*x - D*y*y) == 1; }
inline void brahmagupta_compose(i64 x1, i64 y1, i64 x2, i64 y2, i64 D, i64& xr, i64& yr) {
  xr = x1*x2 + D*y1*y2; yr = x1*y2 + x2*y1;
}
inline double madhava_pi_approx(u32 terms) {
  double s = 0.0;
  for (u32 k=0; k<terms; ++k) s += ((k & 1u) ? -1.0 : 1.0) / double(2u*k + 1u);
  if (terms > 0u) s += ((terms & 1u) ? -1.0 : 1.0) / double(4u * terms);
  return 4.0 * s;
}
// D15P45-P47: Horn forward-chainer, clause SAT check & CSP != arc-pruning
struct HornRule { u32 body_mask; u32 head_bit; };
inline u32 horn_forward_chain(u32 facts, const HornRule* rules, u32 n_rules) {
  bool ch = true;
  while (ch) {
    ch = false;
    for (u32 i=0; i<n_rules; ++i)
      if ((facts & rules[i].body_mask) == rules[i].body_mask && !(facts & rules[i].head_bit)) {
        facts |= rules[i].head_bit; ch = true;
      }
  }
  return facts;
}
inline bool clause3_sat(u32 assign, u32 pos_mask, u32 neg_mask) {
  return ((assign & pos_mask) != 0u) || (((~assign) & neg_mask) != 0u);
}
inline bool csp_prune_neq(u16& dom_a, u16 dom_b) {
  if (dom_b != 0u && (dom_b & u16(dom_b - 1u)) == 0u) dom_a = u16(dom_a & ~dom_b);
  return dom_a != 0u;
}
// D15P48-P50: A* f-score/consistency, UCB1 tree search & Navya-Nyaya Tarka
inline u32 astar_f_score(u32 g, u32 h) { return g + h; }
inline bool heuristic_consistent(u32 h_u, u32 cost_uv, u32 h_v) { return h_u <= cost_uv + h_v; }
inline float ucb1_score(float wins, u32 visits, u32 parent_visits, float c=1.4142135f) {
  if (!visits) return 1e9f;
  float pv = parent_visits > 1u ? float(parent_visits) : 1.f;
  return (wins / float(visits)) + c * std::sqrt(std::log(pv) / float(visits));
}
inline bool tarka_refutes(bool assumed_h, bool leads_to_absurd) { return assumed_h && leads_to_absurd; }
} // namespace tr::d15
