#pragma once
#include <cstdint>
#include "d27_eval_c1.hpp"
namespace tr::d27 {
// D27P51-P54: Eval health summary & healthy abstention rate guard
struct EvalHealthSummary { u16 evals_run=0, ece_pm=0, hall_pm=0; u8 vajra_halted=0; };
inline bool eval_health_ok(const EvalHealthSummary& s) {
  return !s.vajra_halted && s.evals_run > 0u && s.ece_pm <= 80u && s.hall_pm <= 50u;
}
inline bool abstention_rate_healthy(u16 abstained, u16 total, u16 max_pm) {
  if (total == 0u) return true;
  return u16((u64(abstained) * 1000ull) / u64(total)) <= max_pm;
}
// D27P55-P60: "TREL" lock header, validator & Domain 27 full 60/60 lock
struct EvalLockHeader { u32 magic, ver, parts_locked, checksum; };
inline EvalLockHeader make_eval_lock_header(u32 parts, u32 audit_hash) {
  return EvalLockHeader{0x4C455254u, 1u, parts, audit_hash ^ (parts * 2654435761u)};
}
inline bool eval_lock_header_valid(const EvalLockHeader& h, u32 audit_hash) {
  return h.magic == 0x4C455254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (audit_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain27_full_lock() {
  EvalAuditRing8 log;
  log.record({1u, 24u, 3u, 0u, 100u}); log.record({2u, 25u, 3u, 0u, 200u});
  u32 ah = eval_audit_checksum(log);
  EvalLockHeader hdr = make_eval_lock_header(60u, ah);
  EvalHealthSummary hs{10u, 35u, 15u, 0u};
  return eval_a_self_check() && eval_b_self_check() && eval_health_ok(hs) &&
         ghanapatha_judge_symmetry(1u, 2u) &&
         eval_vajra_release_gate(true, true, true, true) && eval_lock_header_valid(hdr, ah);
}
} // namespace tr::d27
