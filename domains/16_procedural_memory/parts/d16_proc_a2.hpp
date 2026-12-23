#pragma once
#include <cstdint>
#include "d16_proc_a1.hpp"
namespace tr::d16 {
// D16P11-P13: 8-step action playbook, chain validator & Panini Anuvritti inheritance
struct ActionStep { u16 op_code, arg_id; u32 pre_mask, post_mask; };
struct Playbook8 {
  ActionStep steps[8]{}; u8 len=0;
  bool push(ActionStep st) { if (len >= 8u) return false; steps[len++] = st; return true; }
};
inline bool playbook_validate_chain(const Playbook8& pb, u32 init_state) {
  u32 st = init_state;
  for (u8 i=0; i<pb.len; ++i) {
    if ((st & pb.steps[i].pre_mask) != pb.steps[i].pre_mask) return false;
    st |= pb.steps[i].post_mask;
  }
  return pb.len > 0u;
}
inline u32 proc_anuvritti_inherit(u32 base_flags, u32 override_flags, u32 clear_mask) {
  return (base_flags & ~clear_mask) | override_flags;
}
// D16P14-P16: Version upgrade gate, rollback trigger & 8-slot HabitCache
inline bool skill_upgrade_approved(float cur_sr, float cand_sr, u32 cand_runs) {
  return cand_runs >= 3u && cand_sr >= (cur_sr + 0.03f);
}
inline bool proc_rollback_needed(u8 consecutive_fails) { return consecutive_fails >= 2u; }
struct HabitSlot { u32 trigger_hash=0, action_id=0, hits=0; u8 valid=0; };
struct HabitCache8 {
  HabitSlot slots[8]{};
  void put(u32 th, u32 act) {
    int victim = 0; u32 min_h = 0xFFFFFFFFu;
    for (int i=0; i<8; ++i) {
      if (!slots[i].valid || slots[i].trigger_hash == th) { slots[i]={th,act,1u,1u}; return; }
      if (slots[i].hits < min_h) { min_h = slots[i].hits; victim = i; }
    }
    slots[victim] = {th, act, 1u, 1u};
  }
  u32 lookup(u32 th) {
    for (int i=0; i<8; ++i) if (slots[i].valid && slots[i].trigger_hash == th) {
      ++slots[i].hits; return slots[i].action_id;
    }
    return 0u;
  }
};
// D16P17-P20: Chunking compression, VAJRA safety precheck, "TRPM" header & self-check
inline float proc_compression_ratio(u32 raw_steps, u32 macro_steps) {
  return macro_steps ? float(raw_steps) / float(macro_steps) : 0.f;
}
inline bool proc_safety_precheck(u32 req_caps, u32 granted_caps, bool vajra_ok) {
  return vajra_ok && ((granted_caps & req_caps) == req_caps);
}
struct ProcHeaderA { u32 magic, ver, skill_count, checksum; };
inline ProcHeaderA make_proc_header(u32 skills) {
  return ProcHeaderA{0x4D505254u, 1u, skills, skills ^ 0x9E3779B9u};
}
inline bool proc_a_self_check() {
  ProcRegistry16 reg;
  u32 th = proc_trigger_hash("Build_ESP32");
  reg.upsert(ProcSkill{1u, th, 6u, 6u, 3u, 1u, 1u, 0u});
  Playbook8 pb; pb.push({1u,0u,0b01u,0b10u}); pb.push({2u,0u,0b10u,0b100u});
  return reg.find_by_trigger(th) == 0 && proc_should_promote_habit(reg.slots[0]) &&
         playbook_validate_chain(pb, 0b01u) && make_proc_header(1u).magic == 0x4D505254u;
}
} // namespace tr::d16
