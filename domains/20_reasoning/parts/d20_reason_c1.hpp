#pragma once
#include <cstdint>
#include <cmath>
#include "d20_reason_b2.hpp"
namespace tr::d20 {
// D20P41-P42: 8-step tamper-evident reasoning audit log & FNV-1a seal
struct ReasonTraceItem { u16 step_id=0; u8 kind=0, ok=0; u32 hash=0; };
struct ReasonAuditLog8 {
  ReasonTraceItem items[8]{}; u8 count=0;
  bool push(u16 sid, u8 kind, bool ok, u32 h) {
    if (count >= 8u) return false;
    items[count++] = {sid, kind, u8(ok ? 1u : 0u), h}; return true;
  }
  bool all_ok() const {
    if (!count) return false;
    for (u8 i=0; i<count; ++i) if (!items[i].ok) return false;
    return true;
  }
};
inline u32 reason_audit_seal(const ReasonAuditLog8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= u32(log.items[i].step_id) ^ (u32(log.items[i].kind) << 16) ^ (u32(log.items[i].ok) << 24);
    h *= 16777619u; h ^= log.items[i].hash; h *= 16777619u;
  }
  return h;
}
// D20P43-P46: 4-bin ECE calibration, PRM drop guard, Pareto dominance & Ghanapatha proof check
inline float calibration_ece_4bin(const float conf[4], const float acc[4], const u32 cnt[4], u32 total) {
  if (!total) return 0.f;
  float e = 0.f;
  for (int i=0; i<4; ++i) e += (float(cnt[i]) / float(total)) * std::fabs(acc[i] - conf[i]);
  return e;
}
inline bool prm_monotonic_ok(const float* sc, u8 n, float max_drop=0.25f) {
  for (u8 i=1u; i<n; ++i) if ((sc[i-1u] - sc[i]) > max_drop) return false;
  return n > 0u;
}
inline bool pareto_reasoning_dominates(float acc_a, u32 ms_a, float acc_b, u32 ms_b) {
  return (acc_a >= acc_b && ms_a <= ms_b) && (acc_a > acc_b || ms_a < ms_b);
}
inline bool ghanapatha_proof_reversible(u32 fwd_concl, u32 back_prem, u32 orig_prem) {
  return fwd_concl != 0u && back_prem == orig_prem;
}
// D20P47-P50: Edge reasoning mode, VAJRA safety gate, Darwin-Godel promote & efficiency
inline u8 esp32_reasoning_mode(u32 free_ram, u32 cap_ms) {
  if (free_ram < 32768u || cap_ms < 150u) return 0u;
  if (free_ram < 131072u || cap_ms < 500u) return 1u;
  return 2u;
}
inline bool vajra_reasoning_safe(bool no_harm, bool no_contra, bool sla_ok) {
  return no_harm && no_contra && sla_ok;
}
inline bool darwin_godel_strategy_promote(float c_acc, float b_acc, float c_ece, float b_ece) {
  return c_acc >= (b_acc + 0.02f) && c_ece <= (b_ece + 0.005f);
}
inline float reasoning_efficiency_score(float acc, u32 think_toks, u32 ref_toks=256u) {
  float norm = float(think_toks ? think_toks : 1u) / float(ref_toks ? ref_toks : 1u);
  return acc / (norm > 0.25f ? norm : 0.25f);
}
} // namespace tr::d20
