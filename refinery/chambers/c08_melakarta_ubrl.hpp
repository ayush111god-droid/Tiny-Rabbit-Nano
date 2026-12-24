#pragma once
#include <cstdint>
#include "c07_sulba_shilpa.hpp"
namespace tr::refinery {
// Chamber 08 (P1051-P1200): Melakarta/Katapayadi & 9-Layer UBRL Universal Binary
// P1051-P1090: Katapayadi 2-digit reversal & 72-Melakarta chakra (1..12) / pos (1..6)
inline u8 katapayadi_decode(u8 first_digit, u8 second_digit) {
  return u8((second_digit % 10u) * 10u + (first_digit % 10u));
}
inline u8 melakarta_chakra(u8 raga1_72) {
  if (raga1_72 < 1u || raga1_72 > 72u) return 0u;
  return u8(((raga1_72 - 1u) / 6u) + 1u);
}
inline u8 melakarta_pos_in_chakra(u8 raga1_72) {
  if (raga1_72 < 1u || raga1_72 > 72u) return 0u;
  return u8(((raga1_72 - 1u) % 6u) + 1u);
}
inline bool melakarta_is_prati_madhyama(u8 raga1_72) { return raga1_72 >= 37u && raga1_72 <= 72u; }
// P1091-P1150: 9-Layer UBRL Header ("UBRL" = 0x4C524255u; DRAFT=4, NORMAL=7, ULTRA=10)
struct UbrlRefHeader {
  u32 magic=0; u8 layer_id=0, quality_tier=0; u16 flags=0; u32 payload_bytes=0, crc=0;
};
inline bool ubrl_tier_valid(u8 tier) { return tier == 4u || tier == 7u || tier == 10u; }
inline u32 ubrl_header_crc(const UbrlRefHeader& h) {
  u32 c = 2166136261u ^ h.magic; c *= 16777619u;
  c ^= (u32(h.layer_id) << 24) | (u32(h.quality_tier) << 16) | u32(h.flags); c *= 16777619u;
  c ^= h.payload_bytes; c *= 16777619u;
  return c;
}
inline UbrlRefHeader make_ubrl_ref_header(u8 layer_id, u8 tier, u32 payload_bytes) {
  UbrlRefHeader h{0x4C524255u, layer_id, tier, 0u, payload_bytes, 0u};
  h.crc = ubrl_header_crc(h); return h;
}
inline bool ubrl_ref_header_valid(const UbrlRefHeader& h) {
  return h.magic == 0x4C524255u && h.layer_id >= 1u && h.layer_id <= 9u &&
         ubrl_tier_valid(h.quality_tier) && h.crc == ubrl_header_crc(h);
}
// P1151-P1200: Chamber 08 self-check & Phase 094 combined lock
inline bool chamber08_self_check() {
  // Dheera Sankarabharanam = 29 (dhi=9, ra=2 -> 29, Chakra 5, pos 5)
  u8 r = katapayadi_decode(9u, 2u);
  auto hdr = make_ubrl_ref_header(5u, 7u, 4096u);
  return r == 29u && melakarta_chakra(r) == 5u && melakarta_pos_in_chakra(r) == 5u &&
         !melakarta_is_prati_madhyama(r) && melakarta_is_prati_madhyama(65u) &&
         ubrl_ref_header_valid(hdr);
}
inline bool refinery_p094_lock() { return chamber07_self_check() && chamber08_self_check(); }
} // namespace tr::refinery
