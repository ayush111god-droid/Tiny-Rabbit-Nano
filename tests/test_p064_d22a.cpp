#include <cstdio>
#include <cmath>
#include "d22_tool_a2.hpp"
using namespace tr::d22;

int main() {
  int pass = 0;
  ToolRegistry16 reg;
  reg.add({1u, 0b0011u, 0b001u, 0b010u, 1u, 0u, 1u, 400u});
  reg.add({2u, 0b0011u, 0b001u, 0b010u, 0u, 0u, 1u, 500u});
  reg.add({3u, 0b0111u, 0b001u, 0b010u, 0u, 1u, 0u, 100u});
  if (reg.count == 3u && reg.find(2u) != nullptr && reg.count_offline() == 2u) ++pass;

  if (tool_schema_valid(0b011u, 0b100u, 0b111u) && !tool_schema_valid(0b011u, 0b100u, 0b001u) &&
      !tool_schema_valid(0b011u, 0b100u, 0b1011u)) ++pass;

  if (std::fabs(karaka_arg_binding_score(3u, 4u) - 0.75f) < 1e-4f &&
      xgrammar_token_mask_ok(0b1010u, 1u) && !xgrammar_token_mask_ok(0b1010u, 2u)) ++pass;

  if (tool_arg_range_ok(5, 0, 10) && !tool_arg_range_ok(11, 0, 10) &&
      tool_arg_enum_ok(2u, 0b0100u) && !tool_arg_enum_ok(1u, 0b0100u)) ++pass;

  u32 k1 = tool_idempotency_key(2u, 0x1234u, 1u), k2 = tool_idempotency_key(2u, 0x1234u, 2u);
  if (k1 != 0u && k1 != k2 && tool_timeout_clamped(50u, 100u, 5000u) == 100u) ++pass;

  if (tool_select_best(reg, 0b0011u, true, 1u) == 2u &&
      tool_select_best(reg, 0b0111u, true, 2u) == 0u &&
      tool_select_best(reg, 0b0111u, false, 2u) == 3u) ++pass;

  if (panini_apavada_tool_override(7u, true, 1u) == 7u &&
      panini_apavada_tool_override(7u, false, 1u) == 1u) ++pass;

  if (tool_batch_parallel_ok(false, false, 0b11u, 0b11u) &&
      tool_batch_parallel_ok(true, false, 0b01u, 0b10u) &&
      !tool_batch_parallel_ok(true, false, 0b01u, 0b01u)) ++pass;

  ToolCallReq r{9u, 2u, 0xABu, 0b011u, 25u, 120u, 0u};
  if (tool_cost_within_budget(70u, 25u, 100u) && !tool_cost_within_budget(80u, 25u, 100u) &&
      tool_payload_size_ok(2048u, 4096u) && tool_rate_limit_allow(9u, 10u) &&
      tool_call_canonical_hash(r) != 0u) ++pass;

  if (tool_a_self_check()) ++pass;

  std::printf("Phase 064 (D22-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
