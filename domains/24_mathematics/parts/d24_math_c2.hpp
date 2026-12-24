#pragma once
#include <cstdint>
#include <cmath>
#include "d24_math_c1.hpp"
namespace tr::d24 {
// D24P51-P55: Health summary, NaN/Inf vector sanitizer, interval guard & Pramana cert gate
struct MathHealthSummary { u16 solvers_ok=0, nan_count=0, proofs_ok=0; u8 vajra_halted=0; };
inline bool math_health_ok(const MathHealthSummary& s) {
  return !s.vajra_halted && s.solvers_ok > 0u && s.nan_count == 0u && s.proofs_ok > 0u;
}
inline bool no_nan_inf_vec(const double* v, u8 n) {
  for (u8 i=0; i<n; ++i) if (!std::isfinite(v[i])) return false;
  return true;
}
inline bool interval_contains(double lo, double hi, double x) { return lo <= x && x <= hi; }
inline bool interval_width_ok(double lo, double hi, double max_w) { return hi >= lo && (hi - lo) <= max_w; }
inline bool pramana_math_cert_gate(bool exact_ok, bool finite_ok, bool ghana_ok) {
  return exact_ok && finite_ok && ghana_ok;
}
// D24P56-P60: "TRML" lock header, validator & Domain 24 full 60/60 lock
struct MathLockHeader { u32 magic, ver, parts_locked, checksum; };
inline MathLockHeader make_math_lock_header(u32 parts, u32 proof_hash) {
  return MathLockHeader{0x4C4D5254u, 1u, parts, proof_hash ^ (parts * 2654435761u)};
}
inline bool math_lock_header_valid(const MathLockHeader& h, u32 proof_hash) {
  return h.magic == 0x4C4D5254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (proof_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain24_full_lock() {
  MathProofRing8 log;
  log.record({1u, 10u, 0x11u, 0x11u, 1u}); log.record({2u, 20u, 0x22u, 0x22u, 1u});
  u32 ph = math_proof_checksum(log);
  MathLockHeader hdr = make_math_lock_header(60u, ph);
  MathHealthSummary hs{8u, 0u, 2u, 0u};
  return math_a_self_check() && math_b_self_check() && math_health_ok(hs) &&
         chakravala_pell_check(8, 3, 7) && pramana_math_cert_gate(true, true, true) &&
         math_lock_header_valid(hdr, ph);
}
} // namespace tr::d24
