#include <cstdio>
#include "../domains/02_inference_engine/parts/d02_inf_c2.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d01;
    using namespace tr::d02;

    LinearStateSlot ls; float in[4] = {10, 10, 10, 10};
    ls.update(in, 4); ls.update(in, 4);
    chk(ls.state[0] > 1.8f && ls.state[0] < 2.0f, "01. O(1) LinearStateSlot decays smoothly");

    TitansSurpriseGate sg{0.5f};
    float p[2] = {1.0f, 1.0f}, same[2] = {1.1f, 0.9f}, shock[2] = {3.0f, -1.0f};
    chk(!sg.should_memorize(p, same, 2) && sg.should_memorize(p, shock, 2), "02. TitansSurpriseGate triggers only on high surprise");

    float sm[2] = {10, 20}, lm[2] = {0, 40}, bl[2]{};
    chk(mag_memory_blend(bl, sm, lm, 0.5f, 2) && bl[0] == 5.0f && bl[1] == 30.0f, "03. Titans MAG blends short & long memory");
    chk(!mag_memory_blend(bl, sm, lm, 1.5f, 2), "04. Adversarial: out-of-range MAG alpha rejected");

    PaniniFsm<2> fsm; fsm.add_edge(0, {2, 2}, 1);
    float lg[4] = {99.0f, 88.0f, 1.0f, 77.0f}; XorShift64 rng{7};
    chk(panini_constrained_sample(lg, 4, fsm, rng) == 2, "05. Panini-Backus constrained sampler forces legal token 2");

    float probs[3] = {0.02f, 0.95f, 0.03f};
    chk(early_exit_ready(probs, 3, 0.92f), "06. Early-Exit fires when confidence >= 0.92");

    float src[3] = {1.0f, -0.5f, 0.0f}; int8_t q[3]{};
    float sc = quantize_act_i8(q, src, 3);
    chk(q[0] == 127 && q[1] == -64 && sc > 0.0f, "07. Symmetric int8 activation quantizer exact");

    InfSessionConfig cfg{};
    chk(validate_session_config(cfg) && !validate_session_config({-1.0f, 1.0f, 2.0f, 0.9f, 4, ElasticDepth::NORMAL_50}), "08. Session config validator blocks negative temp");

    uint8_t w[4] = {1, 2, 3, 4}; uint64_t h = fnv1a_64(w, 4);
    chk(verify_weight_integrity(w, 4, h) && !verify_weight_integrity(w, 4, h ^ 1ULL), "09. Weight integrity hash detects tampered shard");

    chk(domain02_full_lock(), "10. Domain02Lock passes 1,000-op BitLinear, Madhava RoPE & LoRA+MAG benches");

    std::printf("PHASE 006 (D02-C PARTS 41-60) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
