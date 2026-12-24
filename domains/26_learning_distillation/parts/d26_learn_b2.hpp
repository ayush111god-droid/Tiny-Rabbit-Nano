#pragma once
#include <cstdint>
#include "d26_learn_b1.hpp"
namespace tr::d26 {
// D26P31-P33: 8-slot prioritized replay ring
struct ReplaySlot { u32 sample_id=0; float priority=0.f; u16 domain_id=0; u8 tier=0; };
struct ReplayRing8 {
  ReplaySlot s[8]{}; u8 count=0;
  bool push(const ReplaySlot& x) { if (count >= 8u || x.sample_id == 0u) return false; s[count++] = x; return true; }
  u32 max_priority_id() const {
    u32 best_id = 0u; float best_p = -1.f;
    for (u8 i = 0u; i < count; ++i)
      if (s[i].priority > best_p) { best_p = s[i].priority; best_id = s[i].sample_id; }
    return best_id;
  }
};
// D26P34-P38: 15 GB microSD GLUTTONY partition guard, curriculum, EMA & compression ratio
constexpr u64 GLUTTONY_SD_CAP_MB = 15360ull;
inline bool gluttony_sd_partition_ok(u64 used_mb, u64 add_mb, u64 cap_mb) {
  return (used_mb + add_mb) <= cap_mb;
}
inline bool curriculum_difficulty_ok(u8 stage, u8 diff) { return diff <= u8(stage + 1u); }
inline float ema_weight_update(float ema, float w, float decay) { return decay * ema + (1.f - decay) * w; }
inline float student_compression_ratio(u64 teacher_b, u64 student_b) {
  return student_b > 0ull ? (float(teacher_b) / float(student_b)) : 0.f;
}
// D26P39-P40: D26-B self-check
inline bool learn_b_self_check() {
  const i32 w[5] = {-1, 0, 1, 1, -1}; i32 u[5]{};
  bitnet_unpack5_byte(bitnet_pack5_byte(w), u);
  return u[0]==-1 && u[1]==0 && u[2]==1 && u[3]==1 && u[4]==-1 &&
         gluttony_sd_partition_ok(8000ull, 2000ull, GLUTTONY_SD_CAP_MB) &&
         catastrophic_forgetting_ok(0.89f, 0.90f, 0.02f);
}
} // namespace tr::d26
