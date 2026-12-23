#include <cstdio>
#include <cmath>
#include "d18_rerank_c2.hpp"
using namespace tr::d18;

int main() {
  int pass = 0;
  RerankCache8 rc; rc.put(0xAAu, 101u, 0.91f);
  if (rc.lookup(0xAAu) == 101u && rc.lookup(0xBBu) == 0u) ++pass;

  if (query_specificity_ratio(3.f, 1.5f) > 1.99f &&
      adaptive_hybrid_alpha(2.5f) > adaptive_hybrid_alpha(1.f)) ++pass;

  const float lg[4]={2.f, 1.f, 0.f, -1.f}; float p[4]{};
  listwise_softmax_top4(lg, p, 1.f);
  if (p[0] > p[1] && p[1] > p[2] && std::fabs(p[0]+p[1]+p[2]+p[3]-1.f) < 1e-4f) ++pass;

  const float q[4]={0.25f, 0.25f, 0.25f, 0.25f};
  if (kl_divergence_4(p, p) < 1e-5f && kl_divergence_4(p, q) > 0.1f) ++pass;

  const u32 r1[4]={1u,2u,3u,4u}, r2[4]={4u,3u,2u,1u};
  if (std::fabs(kendall_tau_4(r1, r1) - 1.f) < 1e-4f &&
      std::fabs(kendall_tau_4(r1, r2) + 1.f) < 1e-4f) ++pass;

  const u8 rel[4]={1u, 0u, 1u, 0u};
  if (std::fabs(map_score_4(rel) - ((1.f + 2.f/3.f) * 0.5f)) < 1e-4f) ++pass;

  if (rerank_quantize_score_u8(0.5f) == 128u && rerank_esp32_fast_gate(12u, 4096u) &&
      !rerank_esp32_fast_gate(32u, 4096u) && ghanapatha_rank_stable(9u, 9u)) ++pass;

  RerankTelemetry tel{};
  telemetry_update(tel, true, false, 0.7f); telemetry_update(tel, false, false, 0.7f);
  if (std::fabs(rerank_stage2_rate(tel) - 0.5f) < 1e-4f &&
      rerank_should_retune(0.72f, 0.80f) && !rerank_should_retune(0.85f, 0.80f)) ++pass;

  if (rerank_audit_pass(true, true, true) && !rerank_audit_pass(true, false, true) &&
      std::fabs(rerank_context_efficiency(300u, 500u) - 0.6f) < 1e-4f &&
      rerank_active_mode(true, true) == 2u && rerank_active_mode(true, false) == 1u &&
      rerank_active_mode(false, false) == 0u) ++pass;

  if (domain18_full_lock()) ++pass;

  std::printf("Phase 054 (D18-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
