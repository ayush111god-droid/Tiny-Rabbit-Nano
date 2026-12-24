#include <cstdio>
#include "d22_tool_c2.hpp"
using namespace tr::d22;

int main() {
  int pass = 0;
  ToolAuditRing8 log;
  log.record({1u, 5u, 0u, 0u, 10u});
  u32 h1 = tool_audit_checksum(log);
  log.record({2u, 6u, 0u, 1u, 25u});
  if (h1 != tool_audit_checksum(log) && log.count == 2u) ++pass;

  if (tool_vajra_gate_ok(false, 1u, false) && tool_vajra_gate_ok(false, 2u, true) &&
      !tool_vajra_gate_ok(false, 2u, false) && !tool_vajra_gate_ok(true, 0u, true)) ++pass;

  if (tool_secret_redaction_ok(true, true) && !tool_secret_redaction_ok(true, false) &&
      tool_esp32_uart_frame_ok(64u, 115200u, true) && !tool_esp32_uart_frame_ok(64u, 9600u, true)) ++pass;

  if (ghanapatha_tool_roundtrip_ok(0xCAFEu, 0xCAFEu) && !ghanapatha_tool_roundtrip_ok(0u, 0u)) ++pass;

  if (darwin_godel_tool_upgrade(0.95f, 0.92f, 100.f, 100.f) &&
      darwin_godel_tool_upgrade(0.92f, 0.92f, 80.f, 100.f) &&
      !darwin_godel_tool_upgrade(0.92f, 0.92f, 95.f, 100.f)) ++pass;

  if (tool_quota_remaining(100u, 35u) == 65u && tool_quota_remaining(100u, 120u) == 0u &&
      tool_mock_replay_match(h1, h1)) ++pass;

  ToolHealthSummary ok{3u, 0u, 20u, 0u}, bad{3u, 1u, 20u, 0u};
  if (tool_health_ok(ok) && !tool_health_ok(bad) &&
      tool_version_compat(2u, 2u, 5u, 3u) && !tool_version_compat(1u, 2u, 9u, 0u)) ++pass;

  if (tool_confirmation_required(true, 2u) && !tool_confirmation_required(false, 3u) &&
      tool_dryrun_diff_safe(3u, 5u, false) && !tool_dryrun_diff_safe(1u, 5u, true)) ++pass;

  if (tool_dispatch_commit_gate(true, true, true, true) &&
      !tool_dispatch_commit_gate(true, false, true, true)) ++pass;

  if (domain22_full_lock()) ++pass;

  std::printf("Phase 066 (D22-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
