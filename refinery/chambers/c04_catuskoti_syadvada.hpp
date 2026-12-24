#pragma once
#include <cstdint>
#include "c03_navya_nyaya.hpp"
namespace tr::refinery {
// Chamber 04 (P0451-P0600): Catuskoti (4-valued) & Syadvada (7-fold) Logic
// P0451-P0490: Catuskoti tetralemma values & lattice ops
enum class Koti : u8 { SAT=0, ASAT=1, UBHAYA=2, ANUBHAYA=3 };
inline Koti koti_negate(Koti x) {
  switch (x) {
    case Koti::SAT: return Koti::ASAT;
    case Koti::ASAT: return Koti::SAT;
    case Koti::UBHAYA: return Koti::UBHAYA;
    default: return Koti::ANUBHAYA;
  }
}
inline Koti koti_and(Koti a, Koti b) {
  if (a == Koti::ASAT || b == Koti::ASAT) return Koti::ASAT;
  if (a == Koti::SAT) return b;
  if (b == Koti::SAT) return a;
  return (a == b) ? a : Koti::ANUBHAYA;
}
inline Koti koti_or(Koti a, Koti b) {
  if (a == Koti::SAT || b == Koti::SAT) return Koti::SAT;
  if (a == Koti::ASAT) return b;
  if (b == Koti::ASAT) return a;
  return (a == b) ? a : Koti::UBHAYA;
}
// P0491-P0540: Syadvada Saptabhanginaya 7-fold predication (3-bit basis: asti|nasti|avaktavya)
constexpr u8 SYAD_ASTI      = 1u << 0; // 1: is
constexpr u8 SYAD_NASTI     = 1u << 1; // 2: is not
constexpr u8 SYAD_AVAKTAVYA = 1u << 2; // 4: inexpressible
inline bool syadvada_valid_bhanga(u8 mask) { return mask >= 1u && mask <= 7u; }
inline bool syadvada_requires_abstain(u8 mask) {
  return !syadvada_valid_bhanga(mask) || (mask & SYAD_AVAKTAVYA) != 0u;
}
inline bool syadvada_needs_context_split(u8 mask) {
  return (mask & SYAD_ASTI) != 0u && (mask & SYAD_NASTI) != 0u;
}
// P0541-P0570: Epistemic routing combining Navya-Nyaya + Catuskoti
inline u8 epistemic_action(Koti k, u8 syad_mask, u8 fallacy_mask) {
  // 0=ABSTAIN, 1=ASSERT, 2=REFUTE, 3=QUALIFY_CONTEXT
  if (!hetvabhasa_clean(fallacy_mask) || syadvada_requires_abstain(syad_mask) || k == Koti::ANUBHAYA) return 0u;
  if (k == Koti::UBHAYA || syadvada_needs_context_split(syad_mask)) return 3u;
  return (k == Koti::SAT) ? 1u : 2u;
}
// P0571-P0600: Chamber 04 self-check & Phase 092 combined lock
inline bool chamber04_self_check() {
  return koti_negate(Koti::SAT) == Koti::ASAT && koti_and(Koti::SAT, Koti::UBHAYA) == Koti::UBHAYA &&
         koti_or(Koti::ASAT, Koti::SAT) == Koti::SAT && syadvada_valid_bhanga(7u) &&
         syadvada_requires_abstain(SYAD_AVAKTAVYA) &&
         epistemic_action(Koti::SAT, SYAD_ASTI, 0u) == 1u &&
         epistemic_action(Koti::UBHAYA, SYAD_ASTI | SYAD_NASTI, 0u) == 3u;
}
inline bool refinery_p092_lock() { return chamber03_self_check() && chamber04_self_check(); }
} // namespace tr::refinery
