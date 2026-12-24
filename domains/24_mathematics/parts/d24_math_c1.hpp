#pragma once
#include <cstdint>
#include <cmath>
#include "d24_math_a2.hpp"
#include "d24_math_b2.hpp"
namespace tr::d24 {
// D24P41-P42: 8-step symbolic/numeric proof ledger & FNV-1a chain digest
struct MathProofStep { u16 step_id=0, rule_id=0; u32 lhs_h=0, rhs_h=0; u8 verified=0; };
struct MathProofRing8 {
  MathProofStep s[8]{}; u8 count=0;
  bool record(const MathProofStep& x) { if (count >= 8u) return false; s[count++] = x; return true; }
};
inline u32 math_proof_checksum(const MathProofRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= (u32(log.s[i].step_id) << 16) | u32(log.s[i].rule_id); h *= 16777619u;
    h ^= log.s[i].lhs_h ^ log.s[i].rhs_h ^ u32(log.s[i].verified); h *= 16777619u;
  }
  return h;
}
// D24P43-P46: Chakravala Pell verifier, finite numeric closeness & Ghanapatha inverse check
inline bool chakravala_pell_check(i64 x, i64 y, i64 N) {
  return x > 0 && y > 0 && N > 0 && (x * x - N * y * y == 1);
}
inline bool numeric_close(double a, double b, double abs_tol, double rel_tol) {
  if (!std::isfinite(a) || !std::isfinite(b)) return false;
  double diff = std::fabs(a - b);
  double scale = std::fabs(a) > std::fabs(b) ? std::fabs(a) : std::fabs(b);
  return diff <= abs_tol || diff <= rel_tol * scale;
}
inline bool ghanapatha_identity_check(double orig, double roundtrip, double tol) {
  return numeric_close(orig, roundtrip, tol, tol);
}
// D24P47-P50: Welford online variance, Darwin-Godel solver upgrade & Q16.16 fixed-point
inline void welford_step(u32& n, double& mean, double& m2, double x) {
  ++n; double d = x - mean; mean += d / double(n); m2 += d * (x - mean);
}
inline double welford_variance(u32 n, double m2) { return n > 1u ? (m2 / double(n - 1u)) : 0.0; }
inline bool darwin_godel_solver_upgrade(double c_err, double b_err, u32 c_us, u32 b_us) {
  if (!std::isfinite(c_err) || !std::isfinite(b_err)) return false;
  if (c_err <= b_err * 0.90) return true;
  return c_err <= b_err && b_us > 0u && u64(c_us) * 100ull <= u64(b_us) * 85ull;
}
inline i32 esp32_fixed_q16_mul(i32 a, i32 b) { return i32((i64(a) * i64(b)) >> 16); }
} // namespace tr::d24
