#pragma once
#include <cstdint>
#include <cmath>
#include "d15_reason_b2.hpp"
#include "d15_reason_c1.hpp"
namespace tr::d15 {
// D15P51-P52: Deterministic 8-step ProofTrace & FNV-1a chain seal
struct ProofStep { u16 rule_id; u8 verified; u8 pad; u32 state_hash; };
struct ProofTrace8 {
  ProofStep steps[8]{}; u8 count=0;
  bool push(u16 rid, u32 sh, bool ok) {
    if (count >= 8u) return false;
    steps[count++] = ProofStep{rid, u8(ok ? 1u : 0u), 0u, sh}; return true;
  }
  bool all_verified() const {
    if (!count) return false;
    for (u8 i=0; i<count; ++i) if (!steps[i].verified) return false;
    return true;
  }
};
inline u32 proof_chain_hash(const ProofTrace8& tr) {
  u32 h = 2166136261u;
  for (u8 i=0; i<tr.count; ++i) {
    h ^= u32(tr.steps[i].rule_id) ^ (u32(tr.steps[i].verified) << 16); h *= 16777619u;
    h ^= tr.steps[i].state_hash; h *= 16777619u;
  }
  return h;
}
// D15P53-P56: Brier calibration, Best-of-N selector, Pramana symbolic override & abstention
inline float brier_score_mean(const float* probs, const u8* outcomes, u32 n) {
  if (!n) return 0.f;
  float s = 0.f;
  for (u32 i=0; i<n; ++i) { float d = probs[i] - float(outcomes[i] ? 1 : 0); s += d*d; }
  return s / float(n);
}
inline u32 select_best_candidate(const float* scores, u32 n) {
  u32 best = 0u;
  for (u32 i=1u; i<n; ++i) if (scores[i] > scores[best]) best = i;
  return best;
}
inline bool symbolic_override_gate(bool sym_proven, float neural_conf) {
  return sym_proven || (neural_conf >= 0.75f);
}
inline bool should_abstain(float best_conf, bool contradiction, u8 evidence_cnt) {
  return contradiction || evidence_cnt == 0u || best_conf < 0.45f;
}
// D15P57-P60: "TRRL" lock header, validator & Domain 15 full 60/60 lock
struct ReasonLockHeader { u32 magic, ver, parts_locked, checksum; };
inline ReasonLockHeader make_reason_lock_header(u32 parts, u32 trace_hash) {
  return ReasonLockHeader{0x4C525254u, 1u, parts, trace_hash ^ (parts * 2654435761u)};
}
inline bool reason_header_valid(const ReasonLockHeader& h, u32 trace_hash) {
  return h.magic == 0x4C525254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (trace_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain15_full_lock() {
  i64 x=0, y=0, r=0, m=0;
  bool crt = kuttaka_crt2(2, 3, 3, 5, r, m);
  ProofTrace8 pt; pt.push(1u, 0xA1u, true); pt.push(2u, 0xB2u, true);
  u32 th = proof_chain_hash(pt);
  ReasonLockHeader hdr = make_reason_lock_header(60u, th);
  return reason_b_self_check() && kuttaka_egcd(35, 15, x, y) == 5 &&
         crt && r == 8 && m == 15 && chakravala_pell_ok(3, 2, 2) &&
         pt.all_verified() && reason_header_valid(hdr, th);
}
} // namespace tr::d15
