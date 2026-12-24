#include <cstdio>
#include "c04_catuskoti_syadvada.hpp"
using namespace tr::refinery;
int main() {
  int pass = 0;
  if (pramana_strength(PramanaKind::PRATYAKSHA) == 4u && pramana_strength(PramanaKind::NONE) == 0u) ++pass;
  Pancavayava ok{1u,1u,1u,1u,1u,1u}, bad{1u,1u,1u,1u,1u,0u};
  if (pancavayava_valid(ok) && !pancavayava_valid(bad)) ++pass;
  if (hetvabhasa_clean(0u) && hetvabhasa_count(HETV_VIRUDDHA | HETV_ASIDDHA) == 2u) ++pass;
  if (tarka_eliminates(true, true) && !tarka_eliminates(false, true)) ++pass;
  if (pramana_claim_verified(PramanaKind::PRATYAKSHA, ok, 0u) &&
      !pramana_claim_verified(PramanaKind::SHABDA, ok, 0u)) ++pass;
  if (koti_negate(Koti::ASAT) == Koti::SAT && koti_negate(Koti::ANUBHAYA) == Koti::ANUBHAYA) ++pass;
  if (koti_and(Koti::ASAT, Koti::SAT) == Koti::ASAT && koti_or(Koti::SAT, Koti::ANUBHAYA) == Koti::SAT) ++pass;
  if (syadvada_valid_bhanga(1u) && syadvada_valid_bhanga(7u) && !syadvada_valid_bhanga(0u)) ++pass;
  if (syadvada_requires_abstain(SYAD_ASTI | SYAD_AVAKTAVYA) && syadvada_needs_context_split(SYAD_ASTI | SYAD_NASTI)) ++pass;
  if (epistemic_action(Koti::ASAT, SYAD_NASTI, 0u) == 2u &&
      epistemic_action(Koti::SAT, SYAD_ASTI, HETV_BADHITA) == 0u) ++pass;
  if (chamber03_self_check() && chamber04_self_check()) ++pass;
  if (refinery_p092_lock()) ++pass;
  std::printf("Phase 092 (Refinery C03-C04) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
