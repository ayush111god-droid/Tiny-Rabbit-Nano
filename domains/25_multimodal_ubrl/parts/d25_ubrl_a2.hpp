#pragma once
#include <cstdint>
#include <cmath>
#include "d25_ubrl_a1.hpp"
namespace tr::d25 {
// D25P11-P13: 8-channel UBRL multimodal muxer
struct UbrlStreamSlot { u16 stream_id=0; u8 modality=0, tier=TIER_NORMAL; u16 layer_mask=0; u32 ts_ms=0, bytes=0; };
struct UbrlMux8 {
  UbrlStreamSlot s[8]{}; u8 count=0;
  bool add(const UbrlStreamSlot& x) { if (count >= 8u || !ubrl_tier_valid(x.tier)) return false; s[count++] = x; return true; }
  u32 total_bytes() const { u32 b=0; for (u8 i=0; i<count; ++i) b += s[i].bytes; return b; }
  bool has_modality(u8 m) const {
    for (u8 i=0; i<count; ++i) if (s[i].modality == m) return true;
    return false;
  }
};
// D25P14-P18: Shilpa Talamana proportion, OV2640 & VC-02 framing, cross-modal cosine
inline bool shilpa_talamana_ratio_ok(u16 w, u16 h, u16 num, u16 den, u16 tol_pm) {
  if (h == 0u || den == 0u) return false;
  u64 lhs = u64(w) * u64(den) * 1000ull;
  u64 rhs = u64(h) * u64(num) * 1000ull;
  u64 diff = lhs >= rhs ? (lhs - rhs) : (rhs - lhs);
  return diff <= u64(h) * u64(num) * u64(tol_pm);
}
inline u32 ov2640_frame_bytes(u16 w, u16 h, u8 bpp) { return u32(w) * u32(h) * u32(bpp); }
inline u32 vc02_audio_frame_bytes(u32 sr_hz, u16 ms, u8 bps) { return u32((u64(sr_hz) * u64(ms) * u64(bps)) / 1000ull); }
inline float ubrl_crossmodal_cosine(const i32 a[4], const i32 b[4]) {
  double dot = 0.0, na = 0.0, nb = 0.0;
  for (u8 i = 0u; i < 4u; ++i) {
    dot += double(a[i]) * double(b[i]);
    na += double(a[i]) * double(a[i]);
    nb += double(b[i]) * double(b[i]);
  }
  double denom = std::sqrt(na * nb);
  return denom > 1e-9 ? float(dot / denom) : 0.f;
}
// D25P19-P20: D25-A self-check
inline bool ubrl_a_self_check() {
  UbrlPacketHdr h{UBRL_MAGIC, 3u, 2u, TIER_NORMAL, 0u, 1024u, 0x11u};
  return ubrl_hdr_valid(h) && ubrl_layer_mask_for_tier(TIER_ULTRA) == 0x1FFu &&
         shilpa_talamana_ratio_ok(320u, 240u, 4u, 3u, 10u);
}
} // namespace tr::d25
