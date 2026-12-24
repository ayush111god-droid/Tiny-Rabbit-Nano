#pragma once
#include <cstdint>
#include "dg_genome_archive.hpp"
namespace tr::evo {
// Phase 098 (DG-02): Sandbox Evaluator, Anvaya-Vyatireka Ablation & Ghanapatha Rollback
struct MutationProposal {
  u32 parent_id=0; u8 domain_id=0, niche_bin=0, touches_core=0;
  u32 patch_hash=0, est_ram_bytes=0, est_flash_bytes=0;
};
struct SandboxResult {
  u8 compile_ok=0; u16 tests_passed=0, tests_total=0;
  u16 base_fitness_pm=0, cand_fitness_pm=0, ablation_without_pm=0, pramana_pm=0;
  u32 pre_state_hash=0, rollback_state_hash=0, peak_ram_bytes=0;
};
constexpr u32 DG_MAX_RAM_BYTES   = 524288u;  // 512 KB strip-safe budget
constexpr u32 DG_MAX_FLASH_BYTES = 131072u;  // 128 KB per-part flash ceiling
inline bool esp32_budget_fits(u32 ram_bytes, u32 flash_bytes) {
  return ram_bytes <= DG_MAX_RAM_BYTES && flash_bytes <= DG_MAX_FLASH_BYTES;
}
inline bool anvaya_vyatireka_causal_ok(u16 cand_pm, u16 base_pm, u16 ablated_pm, u16 min_gain_pm) {
  return cand_pm >= u16(base_pm + min_gain_pm) && cand_pm >= u16(ablated_pm + min_gain_pm);
}
inline bool ghanapatha_rollback_clean(u32 pre_h, u32 post_rollback_h) {
  return pre_h != 0u && pre_h == post_rollback_h;
}
enum class SandboxVerdict : u8 {
  ACCEPT=0, REJECT_CORE_TOUCH=1, REJECT_COMPILE_OR_TEST=2,
  REJECT_NO_CAUSAL_GAIN=3, REJECT_PRAMANA=4, REJECT_ROLLBACK=5, REJECT_BUDGET=6
};
inline SandboxVerdict evaluate_sandbox(const MutationProposal& p, const SandboxResult& r, u16 min_gain_pm) {
  if (p.touches_core || p.domain_id < 1u || p.domain_id > 30u || p.patch_hash == 0u)
    return SandboxVerdict::REJECT_CORE_TOUCH;
  if (!r.compile_ok || r.tests_total == 0u || r.tests_passed != r.tests_total)
    return SandboxVerdict::REJECT_COMPILE_OR_TEST;
  if (!anvaya_vyatireka_causal_ok(r.cand_fitness_pm, r.base_fitness_pm, r.ablation_without_pm, min_gain_pm))
    return SandboxVerdict::REJECT_NO_CAUSAL_GAIN;
  if (r.pramana_pm < 850u) return SandboxVerdict::REJECT_PRAMANA;
  if (!ghanapatha_rollback_clean(r.pre_state_hash, r.rollback_state_hash))
    return SandboxVerdict::REJECT_ROLLBACK;
  if (!esp32_budget_fits(r.peak_ram_bytes > p.est_ram_bytes ? r.peak_ram_bytes : p.est_ram_bytes, p.est_flash_bytes))
    return SandboxVerdict::REJECT_BUDGET;
  return SandboxVerdict::ACCEPT;
}
inline bool dg_p098_self_check() {
  MutationProposal p{0u, 20u, 1u, 0u, 0xBEEFu, 16384u, 4096u};
  SandboxResult r{1u, 12u, 12u, 850u, 890u, 852u, 920u, 0xCAFEu, 0xCAFEu, 16384u};
  return evaluate_sandbox(p, r, 20u) == SandboxVerdict::ACCEPT;
}
} // namespace tr::evo
