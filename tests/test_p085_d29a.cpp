#include <cstdio>
#include <cmath>
#include "d29_obs_a2.hpp"
using namespace tr::d29;

int main() {
  int pass = 0;
  SpanRing8 sr;
  sr.record({1u, 0u, 100u, 40u, 20u, 0u}); sr.record({2u, 1u, 140u, 60u, 24u, 0u});
  if (sr.count == 2u && sr.total_dur_us() == 100u) ++pass;

  LatHist4 h{};
  lat_hist_add(h, 5u); lat_hist_add(h, 25u); lat_hist_add(h, 120u); lat_hist_add(h, 300u);
  if (h.b[0]==1u && h.b[1]==1u && h.b[2]==1u && h.b[3]==1u) ++pass;

  if (std::fabs(tokens_per_sec(50u, 2000u) - 25.f) < 1e-4f && ttft_sla_ok(80u, 150u)) ++pass;

  MemWatermark wm{0u, 0u, 4096u};
  mem_wm_update(wm, 2048u); mem_wm_update(wm, 1024u);
  if (wm.cur_kb == 1024u && wm.peak_kb == 2048u && mem_util_pm(wm.peak_kb, wm.cap_kb) == 500u) ++pass;

  if (kalachakra_window_active(1500u, 1000u, 1000u) && !kalachakra_window_active(2000u, 1000u, 1000u)) ++pass;

  const u32 lat[5] = {100u, 10u, 50u, 20u, 80u};
  if (percentile_u32_8(lat, 5u, 50u) == 50u && percentile_u32_8(lat, 5u, 100u) == 100u) ++pass;

  if (std::fabs(energy_mj_per_tok(2.f, 1000u, 100u) - 20.f) < 1e-4f) ++pass;

  if (cache_hit_rate_pm(85u, 100u) == 850u && trace_sample_keep(1050u, 100u) &&
      !trace_sample_keep(1200u, 100u)) ++pass;

  if (telemetry_overhead_ok(15u, 1000u, 20u) && !telemetry_overhead_ok(25u, 1000u, 20u)) ++pass;

  if (obs_a_self_check()) ++pass;

  std::printf("Phase 085 (D29-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
