#include <cstdio>
#include <cmath>
#include "../include/tr_quant_kernels.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool cond, const char* label) {
    if (cond) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", label); }
}

int main() {
    float x4[4] = {3.0f, 4.0f, 0.0f, 0.0f}, w4[4] = {1, 1, 1, 1}, o4[4] = {};
    tr::rmsnorm(o4, x4, w4, 4, 0.0f);
    check(std::fabs(o4[0] - 1.2f) < 1e-4f && std::fabs(o4[1] - 1.6f) < 1e-4f, "01. RMSNorm exact on [3,4,0,0]");

    float sm[4] = {1000.0f, 1001.0f, 1002.0f, 999.0f};
    tr::softmax(sm, 4);
    float ssum = sm[0] + sm[1] + sm[2] + sm[3];
    check(!std::isnan(ssum) && std::fabs(ssum - 1.0f) < 1e-5f && sm[2] > sm[1],
          "02. Softmax sums to 1.0 and resists 1000+ logit overflow");

    float rv[4] = {1.5f, -2.0f, 0.5f, 3.0f};
    float nb = rv[0]*rv[0] + rv[1]*rv[1] + rv[2]*rv[2] + rv[3]*rv[3];
    tr::apply_rope(rv, 4, 17);
    float na = rv[0]*rv[0] + rv[1]*rv[1] + rv[2]*rv[2] + rv[3]*rv[3];
    check(std::fabs(nb - na) < 1e-4f, "03. RoPE rotation preserves exact L2 vector norm");

    float hb[2] = {0.0f, 2.0f}, hb2[2] = {5.0f, 3.0f};
    tr::swiglu(hb, hb2, 2);
    float exp_v = (2.0f / (1.0f + std::exp(-2.0f))) * 3.0f;
    check(std::fabs(hb[0]) < 1e-6f && std::fabs(hb[1] - exp_v) < 1e-4f, "04. SwiGLU matches analytical SiLU*gate");

    constexpr size_t IN = 32, OUT = 4, GS = 16;
    float x[IN], wf[OUT * IN], ref[OUT], out_q8[OUT], out_q4[OUT];
    for (size_t i = 0; i < IN; ++i) x[i] = std::sin(static_cast<float>(i + 1) * 0.3f);
    for (size_t i = 0; i < OUT * IN; ++i) wf[i] = std::cos(static_cast<float>(i + 1) * 0.17f);

    tr::matmul_fp32(ref, x, wf, IN, OUT);
    int8_t wq8[OUT * IN]; float sc8[OUT * (IN / GS)];
    tr::quantize_q8_0(wf, wq8, sc8, OUT * IN, GS);
    tr::matmul_q8_0(out_q8, x, wq8, sc8, IN, OUT, GS);

    uint8_t wq4[(OUT * IN) / 2]; float sc4[OUT * (IN / GS)];
    tr::pack_q4_0(wf, wq4, sc4, OUT * IN, GS);
    tr::matmul_q4_0(out_q4, x, wq4, sc4, IN, OUT, GS);

    float max_e8 = 0.0f, max_e4 = 0.0f;
    for (size_t r = 0; r < OUT; ++r) {
        float e8 = std::fabs(out_q8[r] - ref[r]); if (e8 > max_e8) max_e8 = e8;
        float e4 = std::fabs(out_q4[r] - ref[r]); if (e4 > max_e4) max_e4 = e4;
    }
    check(max_e8 < 0.05f, "05. INT8 Q8_0 matmul matches FP32 within 0.05 abs error");
    check(max_e4 < 0.45f, "06. INT4 Q4_0 matmul (8x compression) tracks FP32 cleanly");

    int8_t trits[8] = {1, -1, 0, 1, -1, 0, 1, 1};
    uint8_t wt[2] = {};
    tr::pack_ternary_158(trits, wt, 8);
    float tx[4] = {10.0f, 3.0f, 99.0f, 2.0f}, tsc[2] = {1.0f, 0.5f}, tout[2] = {};
    tr::matmul_ternary_158(tout, tx, wt, tsc, 4, 2);
    check(std::fabs(tout[0] - 9.0f) < 1e-5f && std::fabs(tout[1] - 45.5f) < 1e-5f,
          "07. BitNet 1.58-bit ternary add/sub matmul is bit-exact");

    float z4[4] = {0, 0, 0, 0};
    tr::rmsnorm(o4, z4, w4, 4);
    check(!std::isnan(o4[0]) && o4[0] == 0.0f, "08. Adversarial: Zero-vector RMSNorm produces 0 (no NaN)");

    std::printf("MILESTONE 08 (QUANT KERNELS) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
