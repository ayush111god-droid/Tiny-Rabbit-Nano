#pragma once
#include <cstdint>
#include "d26_learn_a2.hpp"
#include "d26_learn_b2.hpp"
namespace tr::d26 {
// D26P41-P42: 8-event distillation audit ring & FNV-1a chain digest
struct DistillAuditEntry { u32 step=0; u8 teacher_id=0, accepted=0; u16 loss_q8=0; u32 ts_ms=0; };
struct DistillAuditRing8 {
  DistillAuditEntry ev[8]{}; u8 count=0;
  bool record(const DistillAuditEntry& e) { if (count >= 8u) return false; ev[count++] = e; return true; }
};
inline u32 distill_audit_checksum(const DistillAuditRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= log.ev[i].step ^ (u32(log.ev[i].teacher_id) << 24) ^ (u32(log.ev[i].loss_q8) << 8); h *= 16777619u;
    h ^= u32(log.ev[i].accepted) ^ log.ev[i].ts_ms; h *= 16777619u;
  }
  return h;
}
// D26P43-P46: 5-Model GLUTTONY gate, Ghanapatha retention & Darwin-Godel checkpoint promotion
inline bool gluttony_campaign_stage_ok(u8 model_idx, u8 total_models, bool prev_locked) {
  return model_idx < total_models && (model_idx == 0u || prev_locked);
}
inline bool ghanapatha_distill_fidelity(float stu_acc, float tch_acc, float min_ret) {
  return tch_acc > 0.f && stu_acc >= (tch_acc * min_ret);
}
inline bool darwin_godel_checkpoint_promote(float c_eval, float b_eval, bool no_forget, bool vajra_ok) {
  return vajra_ok && no_forget && (c_eval >= b_eval + 0.01f);
}
// D26P47-P50: LoRA merge norm guard & Android Termux thermal throttle guard
inline bool lora_merge_norm_ok(float delta_norm, float max_norm) {
  return delta_norm >= 0.f && delta_norm <= max_norm;
}
inline bool termux_train_thermal_ok(u16 soc_temp_c10, u16 max_temp_c10) {
  return soc_temp_c10 <= max_temp_c10;
}
} // namespace tr::d26
