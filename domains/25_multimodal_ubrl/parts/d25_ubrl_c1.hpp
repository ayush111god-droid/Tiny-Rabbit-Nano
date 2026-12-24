#pragma once
#include <cstdint>
#include "d25_ubrl_a2.hpp"
#include "d25_ubrl_b2.hpp"
namespace tr::d25 {
// D25P41-P42: 8-event UBRL multimodal audit ring & FNV-1a chain digest
struct UbrlAuditEntry { u32 pkt_id=0; u8 modality=0, tier=TIER_NORMAL, status=0, pad=0; u32 ts_ms=0; };
struct UbrlAuditRing8 {
  UbrlAuditEntry ev[8]{}; u8 count=0;
  bool record(const UbrlAuditEntry& e) { if (count >= 8u) return false; ev[count++] = e; return true; }
};
inline u32 ubrl_audit_checksum(const UbrlAuditRing8& log) {
  u32 h = 2166136261u;
  for (u8 i=0; i<log.count; ++i) {
    h ^= log.ev[i].pkt_id ^ (u32(log.ev[i].modality) << 24) ^ (u32(log.ev[i].tier) << 16); h *= 16777619u;
    h ^= u32(log.ev[i].status) ^ log.ev[i].ts_ms; h *= 16777619u;
  }
  return h;
}
// D25P43-P46: Cross-platform parity (ESP32/Termux/PC), Ghanapatha codec & DMA guard
inline bool ubrl_cross_platform_parity_ok(u32 esp_h, u32 termux_h, u32 pc_h) {
  return esp_h != 0u && esp_h == termux_h && termux_h == pc_h;
}
inline bool ghanapatha_codec_roundtrip_ok(u32 orig_h, u32 dec_h, float psnr_db, float min_psnr) {
  if (orig_h != 0u && orig_h == dec_h) return true;
  return psnr_db >= min_psnr;
}
inline bool shilpa_strip_dma_safe(u32 strip_b, bool aligned32) {
  return strip_b > 0u && strip_b <= SHILPA_STRIP_BYTES && aligned32;
}
// D25P47-P50: Darwin-Godel codec upgrade & VAJRA media gate
inline bool darwin_godel_ubrl_upgrade(float c_psnr, float b_psnr, u32 c_b, u32 b_b) {
  if (c_psnr < b_psnr) return false;
  if (c_psnr >= b_psnr + 0.5f && c_b <= b_b) return true;
  return b_b > 0u && u64(c_b) * 100ull <= u64(b_b) * 85ull;
}
inline bool ubrl_vajra_media_gate(bool gpio4_clear, bool psram_ok, bool digest_ok) {
  return gpio4_clear && psram_ok && digest_ok;
}
} // namespace tr::d25
