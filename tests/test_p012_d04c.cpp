#include <cstdio>
#include <cmath>
#include "domains/04_speculative_decoding/parts/d04_spec_c2.hpp"

using namespace tr::d04;

int main() {
  int pass = 0;
  const float p[4] = {0.6f, 0.2f, 0.1f, 0.1f}, q[4] = {0.2f, 0.5f, 0.2f, 0.1f};
  auto rd = compute_residual_dist(p, q, 4u);
  if (std::fabs(rd.z - 0.4f) < 1e-4f && std::fabs(rd.p[0] - 1.0f) < 1e-4f) ++pass;

  DraftLatencyTracker lt; lt.update(100.0f, 1000.0f, 3.0f);
  if (lt.speedup(4u) > 2.0f) ++pass;

  if (thermal_spec_depth(6u, 85.0f, 1000u) == 0u && thermal_spec_depth(6u, 75.0f, 1000u) == 3u &&
      ram_budget_allows_spec(16384u, 4u, 2048u) && !ram_budget_allows_spec(4096u, 4u, 2048u)) ++pass;

  MultiDrafterScore md; md.record(1u, 0.95f); md.record(0u, 0.2f);
  if (md.best() == 1u && draft_confidence_stop(0.15f, 0.3f)) ++pass;

  SpecRollbackJournal j; j.push(7u, 2u, 2u, 14u);
  const uint8_t pkt[4] = {0x54u, 0x52u, 0x01u, 0x04u};
  if (vocab_aligned(0xABCULL, 0xABCULL, 2u, 2u) && j.ring[0].kv == 14u && spec_crc16_ccitt(pkt, 4u) != 0u) ++pass;

  SpecFallbackGuard g; g.on_step(0u); g.on_step(0u); g.on_step(0u);
  bool tripped = !g.active();
  for (int i = 0; i < 4; ++i) g.on_step(0u);
  if (tripped && g.active()) ++pass;

  const uint32_t d[3] = {5u, 6u, 7u}, t[3] = {5u, 6u, 9u};
  auto bm = match_draft_batch(d, t, 3u, 88u);
  if (bm.acc == 2u && bm.next_tok == 9u && entropy_gated_depth(6u, 4.5f, 4.0f) == 0u) ++pass;

  const uint16_t hits[3] = {10u, 1u, 5u}, age[3] = {2u, 10u, 4u};
  SpecQuotaAccountant qa; qa.record(4u, 3u);
  if (select_evict_slot(hits, age, 3u) == 1u && std::fabs(qa.accept_ratio() - 0.75f) < 1e-4f) ++pass;

  ReplayRng r1, r2; r1.seed(42u); r2.seed(42u);
  if (r1.next_u32() == r2.next_u32() &&
      check_spec_health(true, true, true, 4u, 4u) == SpecHealth::OK &&
      check_spec_health(false, true, true, 4u, 4u) == SpecHealth::VOCAB_MISMATCH) ++pass;

  if (domain04_full_lock() == 60u) ++pass;

  std::printf("Phase 012 (D04-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
