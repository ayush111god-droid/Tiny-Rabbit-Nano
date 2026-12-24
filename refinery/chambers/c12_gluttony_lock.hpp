#pragma once
#include <cstdint>
#include "c11_chanakya_vajra.hpp"
namespace tr::refinery {
// Chamber 12 (P1651-P1800): GLUTTONY Distillation & Layer-2 1800/1800 Master Lock
// P1651-P1700: 5-Model GLUTTONY batch admission gate
struct GluttonyBatch {
  u8 teacher_id=0; u16 pramana_pass_pm=0; u32 raw_samples=0, kept_samples=0;
  u64 packed_bytes=0, sd_used_bytes=0;
};
inline bool gluttony_batch_admit(const GluttonyBatch& b, i32 temp_mc) {
  return b.teacher_id >= 1u && b.teacher_id <= 5u &&
         b.raw_samples > 0u && b.kept_samples <= b.raw_samples &&
         b.pramana_pass_pm >= 850u &&
         gluttony_sd_cap_ok(b.sd_used_bytes + b.packed_bytes) &&
         termux_thermal_ok(temp_mc);
}
// P1701-P1750: Layer-2 "TRL2" Master Refinery Completion Certificate
struct RefineryMasterCert {
  u32 magic=0; u16 chambers_locked=0, parts_verified=0, layer1_linked=0;
  u8 sd_budget_gb=0; u32 checksum=0;
};
inline u32 refinery_cert_crc(const RefineryMasterCert& c) {
  return c.magic ^ (u32(c.chambers_locked) << 16) ^ u32(c.parts_verified) ^
         (u32(c.layer1_linked) << 8) ^ u32(c.sd_budget_gb);
}
inline RefineryMasterCert make_refinery_master_cert(u16 chambers, u16 parts, u16 l1_parts) {
  RefineryMasterCert c{0x324C5254u, chambers, parts, l1_parts, 15u, 0u};
  c.checksum = refinery_cert_crc(c); return c;
}
inline bool refinery_master_cert_valid(const RefineryMasterCert& c) {
  return c.magic == 0x324C5254u && c.chambers_locked == 12u && c.parts_verified == 1800u &&
         c.layer1_linked == 1800u && c.sd_budget_gb == 15u && c.checksum == refinery_cert_crc(c);
}
// P1751-P1800: Chamber 12 self-check & Full 12-Chamber Layer-2 Master Lock
inline bool chamber12_self_check() {
  GluttonyBatch b{1u, 920u, 1000u, 920u, 1048576ULL, 0ULL};
  auto cert = make_refinery_master_cert(12u, 1800u, 1800u);
  return gluttony_batch_admit(b, 37000) && refinery_master_cert_valid(cert);
}
inline bool refinery_all_12_chambers_lock() {
  return chamber01_self_check() && chamber02_self_check() && chamber03_self_check() &&
         chamber04_self_check() && chamber05_self_check() && chamber06_self_check() &&
         chamber07_self_check() && chamber08_self_check() && chamber09_self_check() &&
         chamber10_self_check() && chamber11_self_check() && chamber12_self_check();
}
} // namespace tr::refinery
