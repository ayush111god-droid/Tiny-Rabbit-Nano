#pragma once
#include <cstdint>
#include "d23_code_b1.hpp"
namespace tr::d23 {
// D23P31-P33: 8-slot compiler diagnostic ring
struct DiagEntry { u16 file_id=0, line=0, code=0; u8 severity=0; };
struct DiagRing8 {
  DiagEntry d[8]{}; u8 count=0;
  bool push(const DiagEntry& x) { if (count >= 8u) return false; d[count++] = x; return true; }
  u8 error_count() const {
    u8 n=0; for (u8 i=0; i<count; ++i) if (d[i].severity >= 2u) ++n;
    return n;
  }
};
// D23P34-P38: UB bounds, ESP32 stack guard, zero-alloc hotpath, Pramana proof & minimality
inline bool ub_bounds_safe(u32 idx, u32 len) { return idx < len; }
inline bool stack_frame_within_esp32(u32 frame_b, u32 max_b) { return frame_b <= max_b; }
inline bool no_alloc_hotpath_ok(u32 heap_allocs, bool allow_alloc) { return allow_alloc || heap_allocs == 0u; }
inline u8 pramana_code_proof_tier(bool werror_ok, bool tests_ok, bool san_ok) {
  if (!werror_ok) return 0u;
  return u8(1u + (tests_ok ? 1u : 0u) + (san_ok ? 1u : 0u));
}
inline bool diff_minimality_ok(u32 churn, u32 max_churn) { return churn > 0u && churn <= max_churn; }
// D23P39-P40: D23-B self-check
inline bool code_b_self_check() {
  BuildReport br{0, 0u, 0u, 120u, 16384u};
  TestSuiteResult ts{10u, 10u, 0u, 0u, 15u};
  return build_gate_passed(br, 65536u) && test_suite_green(ts) &&
         pramana_code_proof_tier(true, true, true) == 3u;
}
} // namespace tr::d23
