#pragma once
#include <cstdint>
#include "d26_learn_a1.hpp"
namespace tr::d26 {
// D26P11-P13: 8-sample curated distillation micro-batch
struct SampleRecord { u32 id=0, hash=0; u16 quality_pm=0, domain_id=0; u8 verified=0; };
struct DistillBatch8 {
  SampleRecord s[8]{}; u8 count=0;
  bool add(const SampleRecord& r) { if (count >= 8u || r.id == 0u) return false; s[count++] = r; return true; }
  u16 mean_quality_pm() const {
    if (count == 0u) return 0u;
    u32 sum = 0u; for (u8 i=0; i<count; ++i) sum += s[i].quality_pm;
    return u16(sum / count);
  }
  u8 verified_count() const {
    u8 n=0; for (u8 i=0; i<count; ++i) if (s[i].verified) ++n;
    return n;
  }
};
// D26P14-P18: EWC anti-forgetting, Titans surprise gate, GLUTTONY weight & Pramana filter
inline float ewc_penalty_step(float fisher, float theta, float theta_old, float lambda) {
  float d = theta - theta_old;
  return 0.5f * lambda * fisher * d * d;
}
inline bool titans_surprise_gate(float grad_norm, float thr) { return grad_norm >= thr; }
inline float gluttony_teacher_weight(u8 tier, float eval_score) {
  float mult = tier >= 3u ? 1.5f : (tier == 2u ? 1.0f : 0.6f);
  return eval_score > 0.f ? (eval_score * mult) : 0.f;
}
inline bool pramana_sample_accept(u16 qual_pm, bool dedup_ok, bool verified) {
  return qual_pm >= 750u && dedup_ok && verified;
}
// D26P19-P20: D26-A self-check
inline bool learn_a_self_check() {
  DistillConfig c{};
  return distill_cfg_valid(c) && bitnet_ternary_quant(0.8f, 1.0f) == 1 &&
         bitnet_ternary_quant(0.2f, 1.0f) == 0 && pramana_sample_accept(850u, true, true);
}
} // namespace tr::d26
