#include <cstdio>
#include "../domains/02_inference_engine/parts/d02_inf_b2.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d02;

    chk(inf_b_self_test(), "01. BitLinear 1.58-bit ternary add/sub matvec exact");

    float gates[4] = {0.2f, 3.0f, 1.0f, 2.0f}; ExpertRoute r0{}, r1{};
    chk(route_top2_experts(gates, 4, r0, r1) && r0.id == 1 && r1.id == 3 && std::fabs(r0.weight + r1.weight - 1.0f) < 1e-5f, "02. Sparse MoE top-2 expert router selects exact top-2");
    chk(active_layer_count(12, ElasticDepth::REFLEX_25) == 3 && active_layer_count(12, ElasticDepth::CHINTAN_100) == 12, "03. MatFormer elastic depth scales 25%..100%");

    // Full Transformer block forward pass (dim=4, hidden=4, 2 Q-heads, 1 KV-head)
    ModelConfig cfg{4, 4, 8, 4, 1, 2, 1};
    float ones[4] = {1,1,1,1}, eye[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    float wkv[8] = {1,0,0,0, 0,1,0,0};
    LayerWeightsView lw{ones, eye, wkv, wkv, eye, ones, eye, eye, eye};
    float kbuf[8]{}, vbuf[8]{}, x[4] = {1.0f, 0.5f, -0.5f, 0.25f};
    float xb[4]{}, q[4]{}, k[2]{}, v[2]{}, hb[4]{}, hb2[4]{}, att[4]{};
    TinyKV kv{kbuf, vbuf, 4, 2};
    chk(transformer_block_fp32(x, lw, kv, 0, cfg, xb, q, k, v, hb, hb2, att) && all_finite(x, 4), "04. Full Transformer block (RMSNorm+RoPE+GQA+SwiGLU) passes & stays finite");

    float lg[4] = {2.0f, 4.0f, 1.0f, 0.0f}; uint32_t rec[1] = {1};
    apply_repetition_penalty(lg, 4, rec, 1, 2.0f);
    chk(std::fabs(lg[1] - 2.0f) < 1e-5f, "05. Repetition penalty dampens repeated token logit");

    apply_temperature(lg, 4, 0.5f);
    chk(std::fabs(lg[0] - 4.0f) < 1e-5f, "06. Temperature scaling sharpens logits");

    XorShift64 rng{12345ULL};
    float slg[4] = {0.0f, 10.0f, 9.5f, -5.0f};
    uint32_t tok = sample_topk(slg, 4, 2, rng);
    chk(tok == 1 || tok == 2, "07. Top-K sampler stays strictly inside top-2 support");

    float emb[8] = {1,2,3,4, 5,6,7,8}, eo[4]{};
    chk(embed_lookup(eo, emb, 1, 4, 2) && eo[0] == 5.0f && !embed_lookup(eo, emb, 2, 4, 2), "08. Embedding lookup verifies bounds");

    StopCriteria sc{2, 10, true};
    chk(should_stop(2, 1, slg, 4, sc) && should_stop(1, 10, slg, 4, sc) && !should_stop(1, 3, slg, 4, sc), "09. StopCriteria halts on EOS or max_steps");

    float flat[4] = {0.25f, 0.25f, 0.25f, 0.25f}, sharp[4] = {0.97f, 0.01f, 0.01f, 0.01f};
    chk(uncertainty_abstain(flat, 4, 1.0f) && !uncertainty_abstain(sharp, 4, 1.0f), "10. Shannon entropy VIVEKA-ABSTAIN triggers on flat uncertainty");

    std::printf("PHASE 005 (D02-B PARTS 21-40) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
