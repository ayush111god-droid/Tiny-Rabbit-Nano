#include <cstdio>
#include <cmath>
#include "d20_reason_b2.hpp"
using namespace tr::d20;

int main() {
  int pass = 0;
  CausalGraph4 cg; cg.add_edge(0u, 1u); cg.add_edge(1u, 3u);
  bool before = cg.has_path(0u, 3u);
  cg.do_cut_incoming(1u);
  if (before && !cg.has_path(0u, 3u) && std::fabs(counterfactual_ite(0.4f, 0.75f) - 0.35f) < 1e-4f) ++pass;

  if (mcts_puct_score(0.5f, 0.8f, 0u, 16u) > mcts_puct_score(0.5f, 0.8f, 10u, 16u) &&
      verifier_reward_shape(true, 0.9f, 4u, 5u) > verifier_reward_shape(true, 0.9f, 10u, 5u)) ++pass;

  if (std::fabs(epistemic_uncertainty(0.9f, 0.4f) - 0.5f) < 1e-4f &&
      should_escalate_compute(0.5f, 500u) && !should_escalate_compute(0.1f, 500u)) ++pass;

  const u8 ok[3]={1u, 1u, 1u}, bad[3]={1u, 0u, 1u};
  if (deductive_chain_sound(ok, 3u) && !deductive_chain_sound(bad, 3u) &&
      inductive_conf_lo(90u, 100u) > 0.80f && inductive_conf_lo(90u, 100u) < 0.90f) ++pass;

  if (nyaya_anvaya_vyatireka(true, true) && !nyaya_anvaya_vyatireka(true, false) &&
      cot_compression_ok(800u, 400u, 0.005f) && !cot_compression_ok(800u, 400u, 0.05f)) ++pass;

  const Clause4 cls[2] = {{0b0011u, 0u}, {0u, 0b0100u}};
  if (sat_count_satisfied(0b0001u, cls, 2u) == 2u &&
      hypothesis_elim_mask(0b1110u, 0b0110u) == 0b1000u) ++pass;

  if (std::fabs(info_gain_binary_split(1.0f, 0.5f, 0.2f, 0.2f) - 0.8f) < 1e-4f &&
      self_critique_delta(0.6f, 0.85f) > 0.24f) ++pass;

  const u32 h_ok[3]={1u,2u,3u}, h_lp[3]={1u,2u,1u};
  if (!reasoning_loop_detected(h_ok, 3u) && reasoning_loop_detected(h_lp, 3u) &&
      multi_hop_attenuation(1.f, 2u, 0.9f) > 0.80f && multi_hop_attenuation(1.f, 2u, 0.9f) < 0.82f) ++pass;

  if (symbolic_tool_delegate(false, true, 0.9f) && !symbolic_tool_delegate(false, false, 0.9f) &&
      reasoning_sla_ok(120u, 200u) && reason20_b_digest(0b1010u, 2u) != 0u) ++pass;

  if (reason20_b_self_check()) ++pass;

  std::printf("Phase 059 (D20-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
