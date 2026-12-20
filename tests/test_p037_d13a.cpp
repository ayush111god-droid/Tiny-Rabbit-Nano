#include <cstdio>
#include <cmath>
#include "d13_mag_a2.hpp"
using namespace tr::d13;

int main() {
  int pass = 0;
  if (!plane_is_persistent(MemoryPlane::WORKING) && plane_is_persistent(MemoryPlane::COLD_ARCHIVE) &&
      u8(MemoryPlane::COLD_ARCHIVE) == 9u) ++pass;

  TitansSurpriseGate tg;
  bool m1 = tg.update(0.5f), m2 = tg.update(1.5f);
  float blended = titans_forget_blend(1.0f, 0.5f, 0.2f);
  if (!m1 && m2 && std::fabs(blended - 1.3f) < 1e-4f) ++pass;

  if (sizeof(MagAtom) == 24u && ebbinghaus_retention(0.f, 5.f) == 1.f &&
      ebbinghaus_retention(5.f, 5.f) < 0.4f && ebbinghaus_retention(5.f, 5.f) > 0.35f) ++pass;

  MagWorkingRing8 wr; wr.push(11u); wr.push(22u);
  if (wr.contains(11u) && !wr.contains(99u) && sizeof(MagEpisodicLink) == 16u) ++pass;

  if (mag_salience(1.f, 1.f, 1.f) == 1.f && mag_can_export_cloud(PrivacyTier::PUBLIC) &&
      !mag_can_export_cloud(PrivacyTier::PERSONAL) && mag_should_consolidate(6u, 10u)) ++pass;

  MagSemanticFact f1{1, 2, 100, 1, 32767, 0}, f2{1, 2, 200, 2, 32767, 0};
  if (mag_fact_supersedes(f1, f2) && !mag_fact_supersedes(f2, f1)) ++pass;

  MagUserPref8 up; up.set(7u, 42u); u32 v=0; bool g1 = up.get(7u, v); up.remove(7u);
  if (g1 && v == 42u && !up.get(7u, v)) ++pass;

  MagRecallBudget rb{128u, 0u, 0u};
  if (std::fabs(mag_gate_blend(0.f, 10.f, 0.f) - 5.f) < 1e-4f &&
      rb.try_add(100u) && !rb.try_add(50u) && rb.remaining() == 28u) ++pass;

  MagAtom atom{1u, 10u, 20u, 1000u, 32767u, 1u, 1u, 0u}; mag_hard_wipe(atom);
  MagVaultHdr hdr; hdr.atoms = 60u;
  if (kalachakra_bucket(0u) == TimeBucket::IMMEDIATE && kalachakra_bucket(200u) == TimeBucket::ARCHIVE &&
      sizeof(MagAuditEntry) == 12u && atom.key_h == 0u && atom.flags == 0xFFu &&
      sizeof(MagVaultHdr) == 16u && hdr.valid()) ++pass;

  if (mag_a_self_check()) ++pass;

  std::printf("Phase 037 (D13-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
