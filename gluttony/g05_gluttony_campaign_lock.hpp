#pragma once
#include <cstdint>
#include "g04_termux_lora_trainer.hpp"
namespace tr::gluttony {
// Phase 104 (G05): 5-Model GLUTTONY Cross-Teacher Verification & "TRGC" Campaign Lock
struct TeacherOutcome {
  u8 teacher_id=0; u16 pre_student_pm=0, post_student_pm=0, pramana_pm=0, ewc_drift_milli=0;
  u64 shard_bytes=0;
};
inline bool teacher_distill_passed(const TeacherOutcome& o, u16 min_gain_pm, u16 max_ewc_milli) {
  return o.teacher_id >= 1u && o.teacher_id <= TEACHER_COUNT &&
         o.post_student_pm >= u16(o.pre_student_pm + min_gain_pm) &&
         o.pramana_pm >= 850u && o.ewc_drift_milli <= max_ewc_milli &&
         o.shard_bytes > 0ULL && align_fat32_32k(o.shard_bytes) <= 3ULL * GIB;
}
struct GluttonyCampaignCert {
  u32 magic=0; u8 teachers_passed=0; u16 avg_gain_pm=0; u64 total_sd_bytes=0; u32 crc=0;
};
inline u32 gluttony_cert_crc(const GluttonyCampaignCert& c) {
  return c.magic ^ u32(c.teachers_passed) ^ (u32(c.avg_gain_pm) << 8) ^
         u32(c.total_sd_bytes) ^ u32(c.total_sd_bytes >> 32);
}
inline GluttonyCampaignCert make_gluttony_campaign_cert(const TeacherOutcome out[TEACHER_COUNT],
                                                        u16 min_gain_pm, u16 max_ewc_milli) {
  u8 ok_n = 0u; u32 gain_sum = 0u; u64 sd_sum = 0ULL;
  for (u8 i = 0u; i < TEACHER_COUNT; ++i) {
    if (teacher_distill_passed(out[i], min_gain_pm, max_ewc_milli)) {
      ++ok_n;
      gain_sum += u32(out[i].post_student_pm - out[i].pre_student_pm);
      sd_sum += align_fat32_32k(out[i].shard_bytes);
    }
  }
  u16 avg = ok_n ? u16(gain_sum / ok_n) : 0u;
  GluttonyCampaignCert c{0x43475254u, ok_n, avg, sd_sum, 0u};
  c.crc = gluttony_cert_crc(c); return c;
}
inline bool gluttony_campaign_cert_valid(const GluttonyCampaignCert& c) {
  return c.magic == 0x43475254u && c.teachers_passed == TEACHER_COUNT &&
         c.avg_gain_pm >= 20u && c.total_sd_bytes <= SD_GLUTTONY_CAP &&
         c.crc == gluttony_cert_crc(c);
}
inline bool g05_self_check() {
  const TeacherOutcome o[TEACHER_COUNT] = {
    {1u, 780u, 830u, 910u, 120u, 2ULL * GIB},
    {2u, 760u, 815u, 920u, 110u, 2ULL * GIB},
    {3u, 750u, 810u, 940u, 100u, 2ULL * GIB},
    {4u, 740u, 795u, 900u, 130u, 2ULL * GIB},
    {5u, 800u, 860u, 960u,  90u, 2ULL * GIB}
  };
  auto cert = make_gluttony_campaign_cert(o, 25u, 250u);
  return gluttony_campaign_cert_valid(cert) && cert.total_sd_bytes == 10ULL * GIB;
}
inline bool gluttony_full_campaign_lock() {
  return g01_self_check() && g02_self_check() && g03_self_check() &&
         g04_self_check() && g05_self_check();
}
} // namespace tr::gluttony
