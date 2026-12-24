#include <cstdio>
#include "d23_code_c2.hpp"
using namespace tr::d23;

int main() {
  int pass = 0;
  CodeAuditRing8 log;
  log.record({1u, 3u, 0u, 2u, 10u});
  u32 h1 = code_audit_checksum(log);
  log.record({2u, 4u, 0u, 3u, 25u});
  if (h1 != code_audit_checksum(log) && log.count == 2u) ++pass;

  if (code_vajra_commit_guard(true, true, true, true) &&
      !code_vajra_commit_guard(false, true, true, true) &&
      !code_vajra_commit_guard(true, true, true, false)) ++pass;

  if (code_esp32_flash_fit(900000u, 1310720u, 60000u, 131072u) &&
      !code_esp32_flash_fit(1400000u, 1310720u, 60000u, 131072u)) ++pass;

  if (ghanapatha_refactor_equiv(0x1234u, 0x1234u) && !ghanapatha_refactor_equiv(0u, 0u)) ++pass;

  if (darwin_godel_code_upgrade(true, 0.90f, 0.85f, 100u, 100u) &&
      darwin_godel_code_upgrade(true, 0.85f, 0.85f, 80u, 100u) &&
      !darwin_godel_code_upgrade(false, 0.95f, 0.85f, 50u, 100u) &&
      !darwin_godel_code_upgrade(true, 0.85f, 0.85f, 95u, 100u)) ++pass;

  if (code_abi_compat_ok(0xAAu, 0xAAu, false) && code_abi_compat_ok(0xAAu, 0xBBu, true) &&
      !code_abi_compat_ok(0xAAu, 0xBBu, false) && code_reproducible_build_ok(h1, h1)) ++pass;

  CodeHealthSummary ok{4u, 0u, 850u, 0u}, lowcov{4u, 0u, 700u, 0u};
  if (code_health_ok(ok) && !code_health_ok(lowcov)) ++pass;

  if (code_rollback_ready(0xBEEFu, true) && !code_rollback_ready(0u, true) &&
      code_license_header_ok(true, true)) ++pass;

  if (code_ci_pipeline_green(true, true, true, true) &&
      !code_ci_pipeline_green(true, false, true, true)) ++pass;

  if (domain23_full_lock()) ++pass;

  std::printf("Phase 069 (D23-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
