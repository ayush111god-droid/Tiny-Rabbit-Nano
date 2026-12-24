#pragma once
#include <cstdint>
#include "d23_code_a2.hpp"
#include "d23_code_b2.hpp"
namespace tr::d23 {
// D23P41-P42: 8-event code patch audit ring & FNV-1a chain digest
struct CodeAuditEntry { u32 patch_id=0; u16 file_id=0; u8 status=0, proof_tier=0; u32 ts_ms=0; };
struct CodeAuditRing8 {
  CodeAuditEntry ev[8]{}; u8 count=0;
  bool record(const CodeAuditEntry& e) { if (count >= 8u) return false; ev[count++] = e; return true; }
};
inline u32 code_audit_checksum(const CodeAuditRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= log.ev[i].patch_id ^ (u32(log.ev[i].file_id) << 16); h *= 16777619u;
    h ^= u32(log.ev[i].status) ^ (u32(log.ev[i].proof_tier) << 8) ^ log.ev[i].ts_ms; h *= 16777619u;
  }
  return h;
}
// D23P43-P46: VAJRA commit guard, ESP32 flash/IRAM fit & Ghanapatha refactor equivalence
inline bool code_vajra_commit_guard(bool no_secrets, bool tests_ok, bool lint_ok, bool gpio4_clear) {
  return no_secrets && tests_ok && lint_ok && gpio4_clear;
}
inline bool code_esp32_flash_fit(u32 flash_b, u32 max_flash_b, u32 iram_b, u32 max_iram_b) {
  return flash_b <= max_flash_b && iram_b <= max_iram_b;
}
inline bool ghanapatha_refactor_equiv(u32 pre_io_h, u32 post_io_h) {
  return pre_io_h != 0u && pre_io_h == post_io_h;
}
// D23P47-P50: Darwin-Godel code upgrade, ABI compat & reproducible build check
inline bool darwin_godel_code_upgrade(bool tests_ok, float c_cov, float b_cov, u32 c_us, u32 b_us) {
  if (!tests_ok || c_cov < b_cov) return false;
  if (c_cov >= b_cov + 0.02f) return true;
  return b_us > 0u && u64(c_us) * 100ull <= u64(b_us) * 85ull;
}
inline bool code_abi_compat_ok(u32 old_sig, u32 new_sig, bool major_bump) {
  return old_sig == new_sig || major_bump;
}
inline bool code_reproducible_build_ok(u32 h1, u32 h2) { return h1 != 0u && h1 == h2; }
} // namespace tr::d23
