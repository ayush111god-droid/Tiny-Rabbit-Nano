#pragma once
#include <cstdint>
namespace tr::evo {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t;

// Phase 097 (DG-01): Darwin-Godel MAP-Elites Archive & E1801+ Allocator
struct CoreSeal { u32 vajra_hash=0, gpio4_hash=0, spi_lock_hash=0, owner_key_hash=0; };
inline bool core_seal_matches(const CoreSeal& a, const CoreSeal& b) {
  return a.vajra_hash != 0u && a.vajra_hash == b.vajra_hash &&
         a.gpio4_hash == b.gpio4_hash && a.spi_lock_hash == b.spi_lock_hash &&
         a.owner_key_hash == b.owner_key_hash;
}
struct GenomeEntry {
  u32 part_id=0, parent_id=0; u8 domain_id=0, niche_bin=0;
  u16 fitness_pm=0, pramana_pm=0; u32 patch_hash=0; u8 promoted=0;
};
struct DarwinGodelArchive16 {
  GenomeEntry entries[16]{}; u8 count=0u; u32 next_e_part=1801u; CoreSeal sealed_core{};
  void init(const CoreSeal& core) { count = 0u; next_e_part = 1801u; sealed_core = core; }
  u32 alloc_e_part() { return next_e_part++; }
  bool admit(const GenomeEntry& g, const CoreSeal& cur_core) {
    if (count >= 16u || !core_seal_matches(sealed_core, cur_core)) return false;
    if (g.part_id < 1801u || g.domain_id < 1u || g.domain_id > 30u) return false;
    if (g.pramana_pm < 850u || g.patch_hash == 0u || g.niche_bin >= 16u) return false;
    for (u8 i = 0u; i < count; ++i) {
      if (entries[i].niche_bin == g.niche_bin && entries[i].domain_id == g.domain_id) {
        if (g.fitness_pm <= entries[i].fitness_pm) return false;
        entries[i] = g; return true;
      }
    }
    entries[count++] = g; return true;
  }
  const GenomeEntry* best_overall() const {
    if (count == 0u) return nullptr;
    u8 bi = 0u;
    for (u8 i = 1u; i < count; ++i)
      if (entries[i].fitness_pm > entries[bi].fitness_pm) bi = i;
    return &entries[bi];
  }
  u8 lineage_depth(u32 part_id) const {
    u8 d = 0u; u32 cur = part_id;
    while (cur >= 1801u && d < 16u) {
      bool ok = false;
      for (u8 i = 0u; i < count; ++i)
        if (entries[i].part_id == cur) { cur = entries[i].parent_id; ++d; ok = true; break; }
      if (!ok) break;
    }
    return d;
  }
};
inline bool dg_p097_self_check() {
  CoreSeal seal{0x1111u, 0x2222u, 0x3333u, 0x4444u};
  DarwinGodelArchive16 a; a.init(seal);
  u32 p1 = a.alloc_e_part();
  GenomeEntry g1{p1, 0u, 20u, 1u, 880u, 920u, 0xAAAAu, 1u};
  return p1 == 1801u && a.admit(g1, seal) && a.best_overall() != nullptr &&
         a.best_overall()->part_id == 1801u && a.lineage_depth(1801u) == 1u;
}
} // namespace tr::evo
