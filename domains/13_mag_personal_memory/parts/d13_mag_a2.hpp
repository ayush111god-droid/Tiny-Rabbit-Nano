#pragma once
#include <cstdint>
#include <cmath>
#include "d13_mag_a1.hpp"
namespace tr::d13 {
// D13P11-P12: Personal SPO semantic fact & temporal conflict resolution
struct MagSemanticFact { u32 subj_h=0, pred_h=0, obj_h=0, epoch=0; u16 conf_q15=32767, pad=0; };
inline bool mag_fact_supersedes(const MagSemanticFact& old_f, const MagSemanticFact& new_f) {
  return old_f.subj_h==new_f.subj_h && old_f.pred_h==new_f.pred_h &&
         old_f.obj_h!=new_f.obj_h && new_f.epoch > old_f.epoch;
}
// D13P13: 8-slot personal user-preference KV store
struct MagUserPref8 {
  u32 keys[8]{}, vals[8]{}; u8 ok[8]{};
  bool set(u32 k, u32 v) {
    for (int i=0;i<8;++i) if (ok[i] && keys[i]==k) { vals[i]=v; return true; }
    for (int i=0;i<8;++i) if (!ok[i]) { keys[i]=k; vals[i]=v; ok[i]=1u; return true; }
    return false;
  }
  bool get(u32 k, u32& out) const {
    for (int i=0;i<8;++i) if (ok[i] && keys[i]==k) { out=vals[i]; return true; }
    return false;
  }
  bool remove(u32 k) {
    for (int i=0;i<8;++i) if (ok[i] && keys[i]==k) { ok[i]=0u; vals[i]=0u; return true; }
    return false;
  }
};
// D13P14-P15: MAG (Memory-as-a-Gate) blend & per-turn recall token budget
inline float mag_gate_blend(float attn_out, float mem_out, float gate_logit) {
  float g = 1.f / (1.f + std::exp(-gate_logit));
  return (1.f - g) * attn_out + g * mem_out;
}
struct MagRecallBudget {
  u32 cap_toks=256, used_toks=0, atoms=0;
  bool try_add(u32 toks) { if (used_toks+toks>cap_toks) return false; used_toks+=toks; ++atoms; return true; }
  u32 remaining() const { return cap_toks>=used_toks ? cap_toks-used_toks : 0u; }
};
// D13P16-P18: Kalachakra temporal bucket, audit record & explicit forget wipe
enum class TimeBucket : u8 { IMMEDIATE=0, TODAY=1, WEEK=2, ARCHIVE=3 };
inline TimeBucket kalachakra_bucket(u32 age_hours) {
  if (age_hours < 1u) return TimeBucket::IMMEDIATE;
  if (age_hours < 24u) return TimeBucket::TODAY;
  return age_hours < 168u ? TimeBucket::WEEK : TimeBucket::ARCHIVE;
}
enum class AuditOp : u8 { ADD=0, UPDATE=1, FORGET=2, RECALL=3 };
struct MagAuditEntry { u32 ts_sec=0, atom_id=0; u8 op=0, plane=0; u16 pad=0; };
inline void mag_hard_wipe(MagAtom& a) { a.key_h=0u; a.val_h=0u; a.strength_q15=0u; a.flags=0xFFu; }
// D13P19-P20: "TRMG" 16B MAG vault header & D13-A self-check
struct MagVaultHdr {
  u32 magic=0x474D5254u; u16 ver=1, planes=10; u32 atoms=0, crc=0;
  bool valid() const { return magic==0x474D5254u && ver>=1u && planes==10u; }
};
inline bool mag_a_self_check() {
  TitansSurpriseGate tg; bool hit = tg.update(2.0f);
  MagVaultHdr hdr; hdr.atoms=12u;
  return hit && !plane_is_persistent(MemoryPlane::WORKING) && plane_is_persistent(MemoryPlane::MAG) &&
         !mag_can_export_cloud(PrivacyTier::LOCAL_ONLY) && hdr.valid();
}
} // namespace tr::d13
