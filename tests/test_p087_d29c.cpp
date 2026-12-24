#include <cstdio>
#include "d29_obs_c2.hpp"
using namespace tr::d29;

int main() {
  int pass = 0;
  ObsAuditRing8 log;
  log.record({1u, 5u, 900u, 0u, 0u, 10u});
  u32 h1 = obs_audit_checksum(log);
  log.record({2u, 6u, 920u, 0u, 0u, 20u});
  if (h1 != obs_audit_checksum(log) && log.count == 2u) ++pass;

  if (ghanapatha_bench_replay_ok(0xABCDu, 0xABCDu) && !ghanapatha_bench_replay_ok(0u, 0u)) ++pass;

  if (darwin_godel_bench_gate(2.5f, true, true) && !darwin_godel_bench_gate(1.5f, true, true) &&
      !darwin_godel_bench_gate(3.0f, false, true)) ++pass;

  if (otel_span_integrity_ok(1u, 2u, 50u) && !otel_span_integrity_ok(1u, 2u, 0u)) ++pass;

  if (dashboard_refresh_sla_ok(200u, 500u) && telemetry_retention_ok(120u, 256u) &&
      !telemetry_retention_ok(300u, 256u)) ++pass;

  ObsHealthSummary ok{10u, 0u, 900u, 0u}, alert{10u, 1u, 900u, 0u};
  if (obs_health_ok(ok) && !obs_health_ok(alert)) ++pass;

  if (bench_release_gate(true, true, true, true) && !bench_release_gate(true, false, true, true)) ++pass;

  ObsLockHeader hdr = make_obs_lock_header(60u, h1);
  if (obs_lock_header_valid(hdr, h1) && !obs_lock_header_valid(hdr, h1 ^ 1u)) ++pass;

  if (!dashboard_refresh_sla_ok(600u, 500u)) ++pass;

  if (domain29_full_lock()) ++pass;

  std::printf("Phase 087 (D29-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
