#pragma once
#include <cstdint>
namespace tr::refinery {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i8 = std::int8_t;

// Chamber 01 (P0001-P0150): Panini Astadhyayi Linguistic & Token Compression
// P0001-P0030: Mahesvara Sutra 14-group bitmask & Pratyahara range compressor
inline u16 mahesvara_group_mask(u8 first_grp, u8 last_grp) {
  if (first_grp > last_grp || last_grp >= 14u) return 0u;
  u16 m = 0u;
  for (u8 g = first_grp; g <= last_grp; ++g) m |= u16(1u << g);
  return m;
}
inline u8 pratyahara_popcount(u16 mask) {
  u8 c = 0u; while (mask) { c += u8(mask & 1u); mask >>= 1u; } return c;
}
// P0031-P0060: Anuvrtti delta inheritance (XOR delta vs parent rule)
struct AnuvrttiRule { u16 rule_id=0, parent_id=0; u32 flags_delta=0; u8 active=0; };
inline u32 anuvrtti_resolve_flags(u32 parent_flags, const AnuvrttiRule& r) {
  return r.active ? (parent_flags ^ r.flags_delta) : parent_flags;
}
// P0061-P0090: Apavada (specific exception overrides general utsarga rule)
struct PaniniCandidate { u16 rule_id=0; u8 specificity=0, is_apavada=0; };
inline u16 apavada_select_winner(const PaniniCandidate& a, const PaniniCandidate& b) {
  if (a.is_apavada != b.is_apavada) return a.is_apavada ? a.rule_id : b.rule_id;
  if (a.specificity != b.specificity) return (a.specificity > b.specificity) ? a.rule_id : b.rule_id;
  return (a.rule_id >= b.rule_id) ? a.rule_id : b.rule_id; // Ashtadhyayi 1.4.2 vipratisedhe param karyam
}
// P0091-P0120: Sandhi boundary normalization & Karaka 6-role frame
inline u8 sandhi_vowel_coalesce(u8 v1, u8 v2) {
  // 0=a, 1=i, 2=u -> a+i=e(3), a+u=o(4), same=long(v+5)
  if (v1 == v2 && v1 <= 2u) return u8(v1 + 5u);
  if (v1 == 0u && v2 == 1u) return 3u;
  if (v1 == 0u && v2 == 2u) return 4u;
  return 255u;
}
struct KarakaFrame { u16 karta=0, karma=0, karana=0, sampradana=0, apadana=0, adhikarana=0; };
inline u8 karaka_filled_roles(const KarakaFrame& k) {
  return u8((k.karta!=0)+(k.karma!=0)+(k.karana!=0)+(k.sampradana!=0)+(k.apadana!=0)+(k.adhikarana!=0));
}
// P0121-P0150: Chamber 01 self-check
inline bool chamber01_self_check() {
  u16 ac = mahesvara_group_mask(0u, 3u); // aC (vowels: sutras 1-4)
  AnuvrttiRule r{102u, 101u, 0x05u, 1u};
  PaniniCandidate gen{10u, 2u, 0u}, exc{11u, 1u, 1u};
  KarakaFrame kf{1u, 2u, 3u, 0u, 0u, 4u};
  return pratyahara_popcount(ac) == 4u && anuvrtti_resolve_flags(0x0Fu, r) == 0x0Au &&
         apavada_select_winner(gen, exc) == 11u && sandhi_vowel_coalesce(0u, 1u) == 3u &&
         karaka_filled_roles(kf) == 4u;
}
} // namespace tr::refinery
