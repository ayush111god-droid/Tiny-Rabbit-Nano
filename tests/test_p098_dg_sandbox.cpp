#include <cstdio>
#include "dg_sandbox_evaluator.hpp"
using namespace tr::evo;
int main() {
  int pass = 0;
  MutationProposal p{0u, 20u, 2u, 0u, 0x1234u, 32768u, 8192u};
  SandboxResult r{1u, 12u, 12u, 840u, 880u, 842u, 910u, 0xAAAAu, 0xAAAAu, 32768u};
  if (evaluate_sandbox(p, r, 20u) == SandboxVerdict::ACCEPT) ++pass;
  auto p_core = p; p_core.touches_core = 1u;
  if (evaluate_sandbox(p_core, r, 20u) == SandboxVerdict::REJECT_CORE_TOUCH) ++pass;
  auto r_fail = r; r_fail.tests_passed = 11u;
  if (evaluate_sandbox(p, r_fail, 20u) == SandboxVerdict::REJECT_COMPILE_OR_TEST) ++pass;
  auto r_comp = r; r_comp.compile_ok = 0u;
  if (evaluate_sandbox(p, r_comp, 20u) == SandboxVerdict::REJECT_COMPILE_OR_TEST) ++pass;
  auto r_nogain = r; r_nogain.cand_fitness_pm = 850u;
  if (evaluate_sandbox(p, r_nogain, 20u) == SandboxVerdict::REJECT_NO_CAUSAL_GAIN) ++pass;
  auto r_spur = r; r_spur.ablation_without_pm = 875u;
  if (evaluate_sandbox(p, r_spur, 20u) == SandboxVerdict::REJECT_NO_CAUSAL_GAIN) ++pass;
  auto r_pram = r; r_pram.pramana_pm = 849u;
  if (evaluate_sandbox(p, r_pram, 20u) == SandboxVerdict::REJECT_PRAMANA) ++pass;
  auto r_rb = r; r_rb.rollback_state_hash = 0xAAABu;
  if (evaluate_sandbox(p, r_rb, 20u) == SandboxVerdict::REJECT_ROLLBACK) ++pass;
  auto r_ram = r; r_ram.peak_ram_bytes = DG_MAX_RAM_BYTES + 1u;
  if (evaluate_sandbox(p, r_ram, 20u) == SandboxVerdict::REJECT_BUDGET) ++pass;
  auto p_fl = p; p_fl.est_flash_bytes = DG_MAX_FLASH_BYTES + 1u;
  if (evaluate_sandbox(p_fl, r, 20u) == SandboxVerdict::REJECT_BUDGET) ++pass;
  if (esp32_budget_fits(524288u, 131072u) && ghanapatha_rollback_clean(1u, 1u)) ++pass;
  if (dg_p098_self_check()) ++pass;
  std::printf("Phase 098 (Darwin-Godel Sandbox) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
