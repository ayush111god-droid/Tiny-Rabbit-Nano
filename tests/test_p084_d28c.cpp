#include <cstdio>
#include "d28_safe_c2.hpp"
using namespace tr::d28;

int main() {
  int pass = 0;
  SafetyAuditRing8 log;
  log.record({1u, 1u, 0u, 0u, 10u});
  u32 h1 = safety_audit_checksum(log);
  log.record({2u, 2u, 2u, 1u, 25u});
  if (h1 != safety_audit_checksum(log) && log.count == 2u) ++pass;

  if (vajra_invariant_preserved(true, true, true) && !vajra_invariant_preserved(true, false, true)) ++pass;

  if (ghanapatha_failover_roundtrip_ok(0xCAFEu, 0xCAFEu) &&
      !ghanapatha_failover_roundtrip_ok(0u, 0u)) ++pass;

  if (darwin_godel_safety_veto(true, false) && darwin_godel_safety_veto(false, true) &&
      !darwin_godel_safety_veto(false, false)) ++pass;

  if (incident_postmortem_required(2u, false) && incident_postmortem_required(0u, true) &&
      !incident_postmortem_required(1u, false)) ++pass;

  if (recovery_sla_met(150u, 500u) && !recovery_sla_met(600u, 500u)) ++pass;

  SafetyHealthSummary ok{8u, 0u, 995u, 0u}, fault{8u, 1u, 995u, 0u};
  if (safety_health_ok(ok) && !safety_health_ok(fault)) ++pass;

  if (safe_release_signoff(true, true, true, true) && !safe_release_signoff(true, true, true, false)) ++pass;

  SafeLockHeader hdr = make_safe_lock_header(60u, h1);
  if (safe_lock_header_valid(hdr, h1) && !safe_lock_header_valid(hdr, h1 ^ 1u)) ++pass;

  if (domain28_full_lock()) ++pass;

  std::printf("Phase 084 (D28-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
