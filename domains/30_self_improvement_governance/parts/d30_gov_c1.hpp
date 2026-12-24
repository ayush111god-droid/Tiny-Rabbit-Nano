#pragma once
#include <cstdint>
#include "d30_gov_b2.hpp"
namespace tr::d30 {
// D30P41-P43: 8-slot FNV-1a hash-chained governance audit ring
struct GovAuditEntry { u32 prop_id=0, ver_id=0, prev_hash=0, chain_hash=0; u8 action=0; };
inline u32 gov_audit_hash(u32 prev_h, u32 prop_id, u32 ver_id, u8 action) {
  u32 h = (prev_h ? prev_h : 2166136261u) ^ prop_id; h *= 16777619u;
  h ^= ver_id; h *= 16777619u; h ^= u32(action); h *= 16777619u;
  return h ? h : 1u;
}
struct GovAuditRing8 {
  GovAuditEntry e[8]{}; u8 count=0; u32 tip_hash=2166136261u;
  bool record(u32 prop_id, u32 ver_id, u8 action) {
    if (count >= 8u || prop_id == 0u) return false;
    u32 nh = gov_audit_hash(tip_hash, prop_id, ver_id, action);
    e[count++] = GovAuditEntry{prop_id, ver_id, tip_hash, nh, action};
    tip_hash = nh; return true;
  }
  bool verify_chain() const {
    u32 cur = 2166136261u;
    for (u8 i = 0u; i < count; ++i) {
      if (e[i].prev_hash != cur) return false;
      cur = gov_audit_hash(cur, e[i].prop_id, e[i].ver_id, e[i].action);
      if (e[i].chain_hash != cur) return false;
    }
    return cur == tip_hash;
  }
};
// D30P44-P46: Ghanapatha rollback equivalence & Anvaya-Vyatireka causal gain check
inline bool ghanapatha_rollback_equiv_ok(u32 pre_hash, u32 post_rollback_hash) {
  return pre_hash != 0u && pre_hash == post_rollback_hash;
}
inline bool anvaya_vyatireka_gain_ok(float gain_with_patch, float gain_without_patch, float min_delta) {
  return (gain_with_patch - gain_without_patch) >= min_delta;
}
// D30P47-P50: VAJRA constitutional invariants & E1801+ expansion readiness
struct VajraConstitution {
  u8 gpio4_stop_active=0, spi_voltage_locked=0, board_b_radio_off=0,
     sd_gluttony_cap_ok=0, owner_veto_intact=0;
};
inline bool vajra_constitution_intact(const VajraConstitution& c) {
  return c.gpio4_stop_active && c.spi_voltage_locked && c.board_b_radio_off &&
         c.sd_gluttony_cap_ok && c.owner_veto_intact;
}
inline bool expansion_manifest_ready(u16 locked_domains, u16 verified_parts, u32 next_part_id) {
  return locked_domains == 30u && verified_parts == 1800u && next_part_id == 1801u;
}
} // namespace tr::d30
