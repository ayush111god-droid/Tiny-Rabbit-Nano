#include <cstdio>
#include <cmath>
#include "../include/tr_attention.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool cond, const char* label) {
    if (cond) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", label); }
}

int main() {
    constexpr uint16_t LAYERS = 2, HEADS = 4, KV_HEADS = 2;
    constexpr uint32_t SEQ = 4, DIM = 8, KV_DIM = 4;
    static float k_mem[LAYERS * SEQ * KV_DIM];
    static float v_mem[LAYERS * SEQ * KV_DIM];
    float att[SEQ] = {};

    tr::KVCache kv{};
    check(kv.init(k_mem, v_mem, LAYERS, SEQ, KV_DIM), "01. KVCache initializes with fixed static buffer");

    float k0[KV_DIM] = {1, 0, 0, 1}, v0[KV_DIM] = {10, 20, 30, 40};
    check(kv.write(0, 0, k0, v0), "02. Write pos=0 into layer 0 KV cache");

    float q0[DIM] = {1, 0, 1, 0, 0, 1, 0, 1}, out[DIM] = {};
    check(tr::gqa_attention(out, q0, kv, 0, 0, DIM, HEADS, KV_HEADS, att), "03. GQA runs cleanly at pos=0");
    check(std::fabs(out[0] - 10.0f) < 1e-4f && std::fabs(out[2] - 10.0f) < 1e-4f &&
          std::fabs(out[4] - 30.0f) < 1e-4f && std::fabs(out[6] - 30.0f) < 1e-4f,
          "04. GQA head sharing (4 Q-heads -> 2 KV-heads) outputs exact V[0]");

    float k1[KV_DIM] = {20, 0, 0, 20}, v1[KV_DIM] = {100, 200, 300, 400};
    kv.write(0, 1, k1, v1);
    check(tr::gqa_attention(out, q0, kv, 0, 1, DIM, HEADS, KV_HEADS, att), "05. GQA runs cleanly at pos=1");
    check(out[0] > 99.0f && out[4] > 299.0f, "06. Causal attention attends sharply to matching key at pos=1");

    for (uint32_t p = 2; p <= 6; ++p) {
        float kp[KV_DIM] = {0, 1, 1, 0}, vp[KV_DIM] = {static_cast<float>(p), 0, 0, static_cast<float>(p)};
        kv.write(0, p, kp, vp);
    }
    check(kv.valid_len(6) == SEQ && tr::gqa_attention(out, q0, kv, 0, 6, DIM, HEADS, KV_HEADS, att) &&
          !std::isnan(out[0]),
          "07. Ring-buffer wrap at pos=6 (>seq_len=4) stays bounded & NaN-free");

    check(!tr::gqa_attention(out, q0, kv, 99, 0, DIM, HEADS, KV_HEADS, att) &&
          !tr::gqa_attention(out, q0, kv, 0, 0, DIM, 4, 3, att),
          "08. Adversarial: Invalid layer & invalid GQA ratio rejected");

    std::printf("MILESTONE 09 (ATTENTION+KV) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
