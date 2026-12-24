#include <cstdio>
#include "dg_genome_archive.hpp"
using namespace tr::evo;
int main() {
  int pass = 0;
  CoreSeal seal{0xA1u, 0xB2u, 0xC3u, 0xD4u}, tampered{0xA1u, 0x00u, 0xC3u, 0xD4u};
  DarwinGodelArchive16 arch; arch.init(seal);
  if (core_seal_matches(seal, seal) && !core_seal_matches(seal, tampered)) ++pass;
  u32 id1 = arch.alloc_e_part(), id2 = arch.alloc_e_part();
  if (id1 == 1801u && id2 == 1802u) ++pass;
  GenomeEntry g1{id1, 0u, 24u, 2u, 860u, 900u, 0x101u, 1u};
  if (arch.admit(g1, seal) && arch.count == 1u) ++pass;
  GenomeEntry g_bad{id2, id1, 24u, 3u, 950u, 950u, 0x202u, 0u};
  if (!arch.admit(g_bad, tampered)) ++pass;
  GenomeEntry g_lowp{id2, id1, 24u, 3u, 950u, 800u, 0x203u, 0u};
  if (!arch.admit(g_lowp, seal)) ++pass;
  GenomeEntry g_base{1800u, 0u, 24u, 3u, 950u, 950u, 0x204u, 0u};
  if (!arch.admit(g_base, seal)) ++pass;
  GenomeEntry g_worse{id2, id1, 24u, 2u, 850u, 920u, 0x205u, 0u};
  if (!arch.admit(g_worse, seal)) ++pass;
  GenomeEntry g_better{id2, id1, 24u, 2u, 910u, 940u, 0x206u, 1u};
  if (arch.admit(g_better, seal) && arch.count == 1u && arch.best_overall()->fitness_pm == 910u) ++pass;
  u32 id3 = arch.alloc_e_part();
  GenomeEntry g3{id3, id2, 20u, 4u, 940u, 960u, 0x307u, 1u};
  if (arch.admit(g3, seal) && arch.count == 2u) ++pass;
  if (arch.best_overall()->part_id == 1803u) ++pass;
  if (arch.lineage_depth(1803u) == 2u) ++pass;
  if (dg_p097_self_check()) ++pass;
  std::printf("Phase 097 (Darwin-Godel Archive) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
