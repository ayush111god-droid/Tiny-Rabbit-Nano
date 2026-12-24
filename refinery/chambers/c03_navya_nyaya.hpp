#pragma once
#include <cstdint>
#include "c02_pingala_chandas.hpp"
namespace tr::refinery {
// Chamber 03 (P0301-P0450): Navya-Nyaya Epistemic & Pramana Verification
// P0301-P0330: 4 Pramanas (Pratyaksha > Anumana > Upamana > Shabda)
enum class PramanaKind : u8 { NONE=0, PRATYAKSHA=1, ANUMANA=2, UPAMANA=3, SHABDA=4 };
inline u8 pramana_strength(PramanaKind k) {
  switch (k) {
    case PramanaKind::PRATYAKSHA: return 4u;
    case PramanaKind::ANUMANA:    return 3u;
    case PramanaKind::UPAMANA:    return 2u;
    case PramanaKind::SHABDA:     return 1u;
    default: return 0u;
  }
}
// P0331-P0360: Pancavayava 5-limb syllogism + Vyapti (invariable concomitance)
struct Pancavayava {
  u8 pratijna=0, hetu=0, udaharana=0, upanaya=0, nigamana=0, vyapti_ok=0;
};
inline bool pancavayava_valid(const Pancavayava& s) {
  return s.pratijna && s.hetu && s.udaharana && s.upanaya && s.nigamana && s.vyapti_ok;
}
// P0361-P0400: 5 classical Hetvabhasa (fallacy) bitmask checks
constexpr u8 HETV_SAVYABHICARA = 1u << 0; // erratic reason
constexpr u8 HETV_VIRUDDHA     = 1u << 1; // contradictory reason
constexpr u8 HETV_SATPRATIPAKSA= 1u << 2; // counterbalanced reason
constexpr u8 HETV_ASIDDHA      = 1u << 3; // unestablished reason
constexpr u8 HETV_BADHITA      = 1u << 4; // contradicted by direct perception
inline bool hetvabhasa_clean(u8 fallacy_mask) { return (fallacy_mask & 0x1Fu) == 0u; }
inline u8 hetvabhasa_count(u8 fallacy_mask) {
  u8 m = u8(fallacy_mask & 0x1Fu), c = 0u;
  while (m) { c += u8(m & 1u); m >>= 1u; }
  return c;
}
// P0401-P0430: Tarka (reductio ad absurdum) & Sambandha evidence gate
inline bool tarka_eliminates(bool leads_to_contradiction, bool vyapti_intact) {
  return leads_to_contradiction && vyapti_intact;
}
inline bool pramana_claim_verified(PramanaKind k, const Pancavayava& s, u8 fallacy_mask) {
  return pramana_strength(k) >= 3u && pancavayava_valid(s) && hetvabhasa_clean(fallacy_mask);
}
// P0431-P0450: Chamber 03 self-check
inline bool chamber03_self_check() {
  Pancavayava s{1u, 1u, 1u, 1u, 1u, 1u};
  return pramana_strength(PramanaKind::PRATYAKSHA) > pramana_strength(PramanaKind::SHABDA) &&
         pramana_claim_verified(PramanaKind::ANUMANA, s, 0u) &&
         !pramana_claim_verified(PramanaKind::ANUMANA, s, HETV_BADHITA) &&
         tarka_eliminates(true, true);
}
} // namespace tr::refinery
