#include <cstdio>
#include <cmath>
#include "d22_tool_b2.hpp"
using namespace tr::d22;

int main() {
  int pass = 0;
  ToolCircuit c{};
  circuit_record_fail(c, 100u, 500u); circuit_record_fail(c, 110u, 500u); circuit_record_fail(c, 120u, 500u);
  if (!circuit_allow(c, 300u) && circuit_allow(c, 620u)) {
    circuit_record_ok(c);
    if (circuit_allow(c, 300u)) ++pass;
  }

  if (tool_retry_backoff_ms(0u, 100u, 1000u) == 100u &&
      tool_retry_backoff_ms(3u, 100u, 1000u) == 800u &&
      tool_retry_backoff_ms(5u, 100u, 1000u) == 1000u) ++pass;

  if (tool_should_retry(1u, 1u, 3u) && !tool_should_retry(2u, 1u, 3u) && !tool_should_retry(1u, 3u, 3u)) ++pass;

  ToolCache8 cache;
  cache.put({5u, 0xAAu, 0xBBu, 1000u});
  if (cache.lookup(5u, 0xAAu, 500u) != nullptr && cache.lookup(5u, 0xAAu, 1000u) == nullptr) ++pass;

  if (tool_output_schema_ok(0b101u, 0b111u) && !tool_output_schema_ok(0b101u, 0b001u) &&
      std::fabs(tool_latency_ema_ms(100.f, 200u, 0.25f) - 125.f) < 1e-4f) ++pass;

  if (pramana_tool_result_trust(true, true, true) == 3u &&
      pramana_tool_result_trust(false, true, true) == 0u &&
      tool_sandbox_policy_ok(0b011u, 0b111u, false, false) &&
      !tool_sandbox_policy_ok(0b011u, 0b111u, true, false)) ++pass;

  ToolPipeline8 pipe;
  pipe.add({1u, 0b001u, 0b010u, 0u});
  pipe.add({2u, 0b100u, 0b1000u, 1u});
  pipe.add({3u, 0b011u, 0b100u, 0u});
  if (pipe.dataflow_valid(0b001u) && !pipe.dataflow_valid(0u)) ++pass;

  if (panini_sandhi_pipe_compat(4u, 4u) && panini_sandhi_pipe_compat(4u, 0xFFFFu) &&
      !panini_sandhi_pipe_compat(4u, 5u) && tool_fallback_select(1u, false, 2u) == 2u) ++pass;

  if (tool_streaming_chunk_ok(512u, 1024u, 2048u, 4096u) &&
      tool_error_rate_pm(5u, 200u) == 25u && tool_slo_healthy(25u, 50u, 120u, 200u)) ++pass;

  if (tool_b_self_check()) ++pass;

  std::printf("Phase 065 (D22-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
