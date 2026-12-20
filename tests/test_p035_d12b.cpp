#include <cstdio>
#include <cmath>
#include "d12_cag_b2.hpp"
using namespace tr::d12;

int main() {
  int pass = 0;
  RadixPrefixTree16 rt;
  int r0 = rt.insert(-1, 100u), r0b = rt.insert(-1, 100u), r1 = rt.insert(int8_t(r0), 200u);
  rt.release(r0);
  if (r0 == r0b && rt.n[r0].refs == 1u && rt.find(int8_t(r0), 200u) == r1) ++pass;

  float k0 = 1.f, k1 = 0.f; cag_rope_rephase_pair(k0, k1, 1.5707963f);
  if (cag_stitch_rope_delta(128u, 64u) == 64 && std::fabs(k0) < 1e-3f && std::fabs(k1 - 1.f) < 1e-3f) ++pass;

  const float kv[4]={-3.f, 1.5f, 0.f, 3.f}; int8_t qi[4]{}; float out[4]{};
  float sc = cag_quantize_kv_i8(kv, qi, 4u); cag_dequant_kv_i8(qi, out, 4u, sc);
  if (std::fabs(out[0] + 3.f) < 0.05f && std::fabs(out[1] - 1.5f) < 0.05f) ++pass;

  if (tenant_prefix_key(1u, 42ull) != tenant_prefix_key(2u, 42ull) &&
      cag_compress_ratio_x100(4096ull, 1024ull) == 400u) ++pass;

  PrefetchQueue8 pq; pq.enqueue(7u); pq.enqueue(9u); u32 id=0; pq.pop(id);
  if (id == 7u && pq.cnt == 1u && cag_can_merge_segs(64u, 64u, 1u, 1u) &&
      cag_evict_needed(1000ull, 400ull) == 600ull) ++pass;

  if (select_cag_mode(2000u, 4096u, 50u) == CagMode::PURE_CAG &&
      select_cag_mode(8000u, 4096u, 50u) == CagMode::HYBRID_CAG_RAG &&
      select_cag_mode(32000u, 4096u, 50u) == CagMode::PURE_RAG) ++pass;

  ModelSigCompat m1{1u, 12, 4, 64, 0}, m2{1u, 12, 4, 64, 0}, m3{1u, 16, 4, 64, 0};
  CagWriteThrottle wt{0, 5000};
  if (m1.matches(m2) && !m1.matches(m3) && wt.allow(1000) && !wt.allow(3000) && wt.allow(6500)) ++pass;

  const u32 toks[5]={11, 22, 33, 0, 0};
  if (cag_trim_pad_toks(toks, 5u, 0u) == 3u && cag_truncate_keep_sinks(100u, 64u, 4u) == 64u &&
      cag_decay_hotness(16u) == 14u && cag_warm_ratio_pm(300u, 400u) == 750u) ++pass;

  CagQuotaGuard qg{1024, 0};
  if (cag_can_fallback_prefill(CagErr::CRC_FAIL) && !cag_can_fallback_prefill(CagErr::OOM) &&
      qg.reserve(600u) && !qg.reserve(500u) && qg.avail_kb() == 424u) ++pass;

  if (cag_b_self_check()) ++pass;

  std::printf("Phase 035 (D12-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
