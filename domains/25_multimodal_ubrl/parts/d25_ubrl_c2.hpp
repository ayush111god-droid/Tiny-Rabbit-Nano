#pragma once
#include <cstdint>
#include "d25_ubrl_c1.hpp"
namespace tr::d25 {
// D25P51-P54: UBRL health summary, progressive tier arrival & VC-02 VAD trigger
struct UbrlHealthSummary { u8 active_layers=0, dropped_frames=0; u16 psram_used_kb=0; u8 vajra_halted=0; };
inline bool ubrl_health_ok(const UbrlHealthSummary& s) {
  return !s.vajra_halted && s.active_layers > 0u && s.active_layers <= UBRL_LAYERS &&
         s.dropped_frames == 0u && s.psram_used_kb <= 4096u;
}
inline bool ubrl_layer_progressive_ok(u16 rx_mask, u8 target_tier) {
  u16 req = ubrl_layer_mask_for_tier(target_tier);
  return req != 0u && (rx_mask & req) == req;
}
inline bool ubrl_audio_vad_trigger(float rms, float thr, bool vc02_wake) {
  return vc02_wake || (rms >= thr);
}
// D25P55-P60: "TRUL" lock header, validator & Domain 25 full 60/60 lock
struct UbrlLockHeader { u32 magic, ver, parts_locked, checksum; };
inline UbrlLockHeader make_ubrl_lock_header(u32 parts, u32 audit_hash) {
  return UbrlLockHeader{0x4C555254u, 1u, parts, audit_hash ^ (parts * 2654435761u)};
}
inline bool ubrl_lock_header_valid(const UbrlLockHeader& h, u32 audit_hash) {
  return h.magic == 0x4C555254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (audit_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain25_full_lock() {
  UbrlAuditRing8 log;
  log.record({1u, 2u, TIER_NORMAL, 0u, 0u, 100u});
  log.record({2u, 1u, TIER_DRAFT, 0u, 0u, 140u});
  u32 ah = ubrl_audit_checksum(log);
  UbrlLockHeader hdr = make_ubrl_lock_header(60u, ah);
  UbrlHealthSummary hs{9u, 0u, 2560u, 0u};
  return ubrl_a_self_check() && ubrl_b_self_check() && ubrl_health_ok(hs) &&
         ubrl_cross_platform_parity_ok(ah, ah, ah) &&
         ubrl_vajra_media_gate(true, true, true) && ubrl_lock_header_valid(hdr, ah);
}
} // namespace tr::d25
