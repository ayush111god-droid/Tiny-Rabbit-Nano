#include <cstdio>
#include <cmath>
#include "../domains/04_speculative_decoding/parts/d04_spec_a2.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d04;

    DraftBatch<3> db;
    chk(db.push({10, 0.8f, 0.9f}) && db.push({20, 0.7f, 0.8f}) && db.push({30, 0.6f, 0.7f}) && !db.push({40, 0.5f, 0.5f}), "01. DraftBatch enforces K-bound zero-malloc");

    chk(std::fabs(accept_probability(0.4f, 0.8f) - 0.5f) < 1e-5f && accept_probability(0.9f, 0.5f) == 1.0f, "02. Exact lossless acceptance probability min(1, p/q)");
    chk(std::fabs(residual_resample_prob(0.7f, 0.3f) - 0.4f) < 1e-5f && residual_resample_prob(0.2f, 0.6f) == 0.0f, "03. Residual resampling probability clamps at 0");

    uint32_t tgt_all[3] = {10, 20, 30}, tgt_mid[3] = {10, 99, 30};
    auto v1 = verify_draft_greedy(db.items, db.len, tgt_all, 77);
    auto v2 = verify_draft_greedy(db.items, db.len, tgt_mid, 77);
    chk(!v1.rejected && v1.accepted == 3 && v1.next_token == 77, "04. Greedy verifier accepts full match + bonus token");
    chk(v2.rejected && v2.accepted == 1 && v2.next_token == 99 && kv_rewind_pos(100, v2.accepted) == 101, "05. Greedy verifier rejects at mismatch & rewinds KV exact");

    float tp[3] = {0.8f, 0.2f, 0.9f}, u[3] = {0.5f, 0.9f, 0.1f}; uint32_t fb[3] = {1, 88, 3};
    auto vs = verify_draft_stochastic(db.items, 3, tp, u, fb, 77);
    chk(vs.rejected && vs.accepted == 1 && vs.next_token == 88, "06. Stochastic verifier rejects when u > p/q & emits fallback");

    SpecDepthController dc{3, 1, 6}; dc.update(3, 3); dc.update(0, 4);
    chk(dc.cur_k == 3, "07. Dynamic depth expands on full accept & shrinks on low accept");

    chk(spec_a_self_test(), "08. Zero-cost N-gram prompt lookup drafts exact 3-token continuation");

    VegaPrewarmTable<4> vp; vp.add(501, PrewarmTarget::OV2640_CAM); vp.add(502, PrewarmTarget::SHILPA_STRIP);
    chk(vp.predict(501) == PrewarmTarget::OV2640_CAM && vp.predict(999) == PrewarmTarget::NONE, "09. VEGA-PIPELINE triggers hardware pre-warm on first token");

    AcceptanceTracker trk; for (int i = 0; i < 5; ++i) trk.record(1, 5);
    chk(spec_is_profitable(1.0f, 12.0f, 10.0f, 4, 0.75f) && !should_enable_spec(trk) && select_draft_source(true, false, 0.1f) == DraftSource::DISABLED, "10. Cost model & low-acceptance safety guard verified");

    std::printf("PHASE 010 (D04-A PARTS 01-20) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
