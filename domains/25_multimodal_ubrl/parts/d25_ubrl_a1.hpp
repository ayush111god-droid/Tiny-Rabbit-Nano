#pragma once
#include <cstdint>
namespace tr::d25 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// D25P01-P03: 9-layer UBRL constants, packet header & validator
constexpr u8 UBRL_LAYERS = 9u;
constexpr u8 TIER_DRAFT = 4u, TIER_NORMAL = 7u, TIER_ULTRA = 10u;
constexpr u32 UBRL_MAGIC = 0x4C524255u; // "UBRL"
struct UbrlPacketHdr {
  u32 magic=UBRL_MAGIC; u8 layer_id=0, modality=0, tier=TIER_NORMAL, flags=0;
  u32 payload_bytes=0, digest=0;
};
inline bool ubrl_tier_valid(u8 t) { return t == TIER_DRAFT || t == TIER_NORMAL || t == TIER_ULTRA; }
inline bool ubrl_hdr_valid(const UbrlPacketHdr& h) {
  return h.magic == UBRL_MAGIC && h.layer_id < UBRL_LAYERS &&
         h.modality <= 4u && ubrl_tier_valid(h.tier);
}
// D25P04-P07: Layer mask per tier, binary digest, tier byte cap & AV sync skew
inline u16 ubrl_layer_mask_for_tier(u8 tier) {
  if (tier == TIER_DRAFT) return 0x00Fu;
  if (tier == TIER_NORMAL) return 0x07Fu;
  if (tier == TIER_ULTRA) return 0x1FFu;
  return 0u;
}
inline u32 ubrl_packet_digest(const u8* data, u32 len) {
  u32 h = 2166136261u;
  for (u32 i = 0u; i < len; ++i) { h ^= u32(data[i]); h *= 16777619u; }
  return h;
}
inline u32 ubrl_tier_max_bytes(u8 tier) {
  if (tier == TIER_DRAFT) return 4096u;
  if (tier == TIER_NORMAL) return 32768u;
  if (tier == TIER_ULTRA) return 262144u;
  return 0u;
}
inline bool ubrl_modality_sync_ok(u32 ts_a, u32 ts_b, u32 max_skew_ms) {
  u32 d = ts_a >= ts_b ? (ts_a - ts_b) : (ts_b - ts_a);
  return d <= max_skew_ms;
}
// D25P08-P10: Melakarta 72-raga audio prosody index & Katapayadi digit fold
inline u8 melakarta_raga_index(u8 chakra_0_11, u8 pos_0_5) {
  if (chakra_0_11 >= 12u || pos_0_5 >= 6u) return 0u;
  return u8(chakra_0_11 * 6u + pos_0_5 + 1u);
}
inline u8 katapayadi_fold_mod10(u32 code) { return u8(code % 10u); }
} // namespace tr::d25
