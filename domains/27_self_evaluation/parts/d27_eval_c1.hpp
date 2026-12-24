#pragma once
#include <cstdint>
#include "d27_eval_a2.hpp"
#include "d27_eval_b2.hpp"
namespace tr::d27 {
// D27P41-P42: 8-event self-evaluation audit ring & FNV-1a chain digest
struct EvalAuditEntry { u32 eval_id=0; u16 domain_id=0; u8 grade=0, abstained=0; u32 ts_ms=0; };
struct EvalAuditRing8 {
  EvalAuditEntry ev[8]{}; u8 count=0;
  bool record(const EvalAuditEntry& e) { if (count >= 8u) return false; ev[count++] = e; return true; }
};
inline u32 eval_audit_checksum(const EvalAuditRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= log.ev[i].eval_id ^ (u32(log.ev[i].domain_id) << 16); h *= 16777619u;
    h ^= u32(log.ev[i].grade) ^ (u32(log.ev[i].abstained) << 8) ^ log.ev[i].ts_ms; h *= 16777619u;
  }
  return h;
}
// D27P43-P46: Ghanapatha order-bias symmetry, Darwin-Godel eval upgrade & sycophancy guard
// win_ab / win_ba: 0=tie, 1=first arg won, 2=second arg won
inline bool ghanapatha_judge_symmetry(u8 win_ab, u8 win_ba) {
  return (win_ab == 0u && win_ba == 0u) || (win_ab == 1u && win_ba == 2u) || (win_ab == 2u && win_ba == 1u);
}
inline bool darwin_godel_eval_upgrade(float c_ece, float b_ece, float c_f1, float b_f1) {
  if (c_ece <= b_ece * 0.90f && c_f1 >= b_f1) return true;
  return c_f1 >= b_f1 + 0.02f && c_ece <= b_ece;
}
inline bool sycophancy_free(bool init_verified, bool flipped_ungrounded) {
  return !(init_verified && flipped_ungrounded);
}
// D27P47-P50: Calibration drift alert & VAJRA eval release gate
inline bool calibration_drift_alert(float cur_ece, float max_ece) { return cur_ece > max_ece; }
inline bool eval_vajra_release_gate(bool ece_ok, bool hall_ok, bool bias_free, bool gpio4_clear) {
  return ece_ok && hall_ok && bias_free && gpio4_clear;
}
} // namespace tr::d27
