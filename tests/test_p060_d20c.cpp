#include <cstdio>
#include <cmath>
#include "d20_reason_c2.hpp"
using namespace tr::d20;

int main() {
  int pass = 0;
  ReasonAuditLog8 log;
  log.push(1u, 0u, true, 0xAAu); log.push(2u, 3u, true, 0xBBu);
  u32 s1 = reason_audit_seal(log);
  log.items[1].hash = 0xBCu;
  if (log.all_ok() && s1 != reason_audit_seal(log)) ++pass;

  const float cf[4]={0.2f,0.5f,0.8f,0.95f}, ac[4]={0.2f,0.5f,0.8f,0.95f};
  const u32 cn[4]={10u,20u,30u,40u};
  if (calibration_ece_4bin(cf, ac, cn, 100u) < 1e-4f) ++pass;

  const float p_ok[3]={0.9f, 0.8f, 0.85f}, p_bad[3]={0.9f, 0.5f, 0.85f};
  if (prm_monotonic_ok(p_ok, 3u, 0.25f) && !prm_monotonic_ok(p_bad, 3u, 0.25f)) ++pass;

  if (pareto_reasoning_dominates(0.90f, 100u, 0.85f, 120u) &&
      !pareto_reasoning_dominates(0.90f, 150u, 0.85f, 120u) &&
      ghanapatha_proof_reversible(7u, 42u, 42u)) ++pass;

  if (esp32_reasoning_mode(16384u, 300u) == 0u && esp32_reasoning_mode(65536u, 300u) == 1u &&
      esp32_reasoning_mode(262144u, 800u) == 2u) ++pass;

  if (vajra_reasoning_safe(true, true, true) && !vajra_reasoning_safe(true, false, true) &&
      darwin_godel_strategy_promote(0.90f, 0.86f, 0.04f, 0.04f) &&
      !darwin_godel_strategy_promote(0.90f, 0.86f, 0.09f, 0.04f)) ++pass;

  if (reasoning_efficiency_score(0.9f, 128u, 256u) > reasoning_efficiency_score(0.9f, 512u, 256u) &&
      select_reason_policy(2u).max_depth == 5u && select_reason_policy(0u).allow_tool == 0u) ++pass;

  if (proof_replay_deterministic(0x1234u, 0x1234u) && !proof_replay_deterministic(0u, 0u) &&
      consensus_quorum_met(2u, 3u) && !consensus_quorum_met(1u, 3u)) ++pass;

  if (abstention_final_gate(0.4f, 0.05f, true) && !abstention_final_gate(0.8f, 0.05f, true) &&
      cross_domain_verify_ok(true, true, true) && reason20_telemetry_health(0.92f, 0.04f)) ++pass;

  if (domain20_full_lock()) ++pass;

  std::printf("Phase 060 (D20-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
