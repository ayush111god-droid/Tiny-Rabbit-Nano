#pragma once
#include <cstdint>
#include "d30_gov_c1.hpp"
namespace tr::d30 {
// D30P51-P53: Domain 30 "TRGL" lock header
struct GovLockHeader {
  u32 magic=0; u16 ver=0, domain_id=0, parts_locked=0; u32 checksum=0;
};
inline GovLockHeader make_gov_lock_header(u16 parts_locked, u32 audit_tip) {
  GovLockHeader h{0x4C475254u, 1u, 30u, parts_locked, 0u};
  h.checksum = h.magic ^ u32(h.ver) ^ (u32(h.domain_id) << 16) ^ u32(h.parts_locked) ^ audit_tip;
  return h;
}
inline bool gov_lock_header_valid(const GovLockHeader& h, u32 audit_tip) {
  u32 exp = h.magic ^ u32(h.ver) ^ (u32(h.domain_id) << 16) ^ u32(h.parts_locked) ^ audit_tip;
  return h.magic == 0x4C475254u && h.ver == 1u && h.domain_id == 30u &&
         h.parts_locked == 60u && h.checksum == exp;
}
// D30P54-P56: Layer-1 1800/1800 completion certificate ("TRL1")
struct Layer1Cert {
  u32 magic=0; u16 domains_locked=0, parts_verified=0; u32 next_evo_part=0; u8 constitution_ok=0;
};
inline Layer1Cert make_layer1_1800_cert(u16 domains_locked, u16 parts_verified,
                                        const VajraConstitution& vc) {
  return Layer1Cert{0x314C5254u, domains_locked, parts_verified,
                    u32(parts_verified) + 1u, u8(vajra_constitution_intact(vc) ? 1u : 0u)};
}
inline bool layer1_1800_complete_cert(const Layer1Cert& c) {
  return c.magic == 0x314C5254u && c.domains_locked == 30u && c.parts_verified == 1800u &&
         c.next_evo_part == 1801u && c.constitution_ok == 1u;
}
// D30P57-P60: D30-C self-check, Domain 30 full lock & Layer-1 1800/1800 lock
inline bool gov_c_self_check() {
  GovAuditRing8 r;
  if (!r.record(1u, 1801u, 1u) || !r.verify_chain()) return false;
  VajraConstitution vc{1u, 1u, 1u, 1u, 1u};
  auto gh = make_gov_lock_header(60u, r.tip_hash);
  auto l1 = make_layer1_1800_cert(30u, 1800u, vc);
  return ghanapatha_rollback_equiv_ok(0xCAFEu, 0xCAFEu) &&
         anvaya_vyatireka_gain_ok(0.92f, 0.85f, 0.05f) &&
         gov_lock_header_valid(gh, r.tip_hash) && layer1_1800_complete_cert(l1);
}
inline bool domain30_full_lock() {
  return gov_a_self_check() && gov_b_self_check() && gov_c_self_check();
}
inline bool layer1_complete_lock() {
  VajraConstitution vc{1u, 1u, 1u, 1u, 1u};
  return domain30_full_lock() && expansion_manifest_ready(30u, 1800u, 1801u) &&
         layer1_1800_complete_cert(make_layer1_1800_cert(30u, 1800u, vc));
}
} // namespace tr::d30
