#include <cstdio>
#include "../domains/02_inference_engine/parts/d02_inf_a2.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d01;
    using namespace tr::d02;

    HardwareProfile esp{PlatformId::ESP32_MCU, 520*1024, 4*1024*1024, 15ULL<<30, 2, 240, false};
    auto be = compute_budget(esp);
    chk(validate_model_config({64, 128, 256, 256, 4, 4, 2}, be), "01. Valid ESP32 ModelConfig accepted");
    chk(!validate_model_config({64, 128, 256, 1024, 4, 4, 2}, be), "02. Adversarial: seq_len > ESP32 cap rejected");

    chk(std::fabs(bakhshali_sqrt(2.0f) - 1.4142135f) < 1e-4f && std::fabs(bakhshali_rsqrt(4.0f) - 0.5f) < 1e-4f, "03. Bakhshali sqrt & rsqrt accurate");
    chk(std::fabs(madhava_sin(1.5707963f) - 1.0f) < 1e-4f && std::fabs(madhava_cos(0.0f) - 1.0f) < 1e-5f, "04. Madhava sin & cos accurate");

    float x[4] = {3.0f, 4.0f, 0.0f, 0.0f}, w[4] = {1,1,1,1}, out[4] = {};
    chk(rmsnorm_fast(out, x, w, 4) && all_finite(out, 4) && std::fabs(out[0] - 0.8485f) < 1e-2f, "05. Bakhshali RMSNorm accurate & finite");

    float rv[4] = {1.0f, 0.0f, 1.0f, 0.0f};
    chk(apply_rope_madhava(rv, 4, 4, 1) && std::fabs(rv[0]*rv[0] + rv[1]*rv[1] - 1.0f) < 1e-4f, "06. Madhava RoPE preserves vector norm");

    float mat[4] = {1, 2, 3, 4}, vx[2] = {2, 1}, mv[2] = {};
    chk(matvec_fp32(mv, mat, vx, 2, 2) && mv[0] == 4.0f && mv[1] == 10.0f, "07. MatVec computes exact dot products");

    float lg[4] = {1.0f, 5.0f, 2.0f, 0.5f};
    chk(argmax_token(lg, 4) == 1 && softmax_stable(lg, 4) && lg[1] > 0.9f, "08. Argmax & stable Softmax verified");

    static uint8_t mem[4096]; VajraArena arena; arena.init(mem, sizeof(mem));
    ScratchWorkspace ws;
    chk(ws.init(arena, 16, 32, 64), "09. ScratchWorkspace allocates cleanly inside VajraArena");

    StreamingWeightCursor cur;
    chk(cur.consume(1024*1024) && !cur.consume(3*1024*1024) && inf_a_self_test(), "10. 3.5 MiB PSRAM cap & Inf-A self-test verified");

    std::printf("PHASE 004 (D02-A PARTS 01-20) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
