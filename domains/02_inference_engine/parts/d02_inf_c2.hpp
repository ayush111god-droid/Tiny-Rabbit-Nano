#pragma once
#include "d02_inf_c1.hpp"

namespace tr::d02 {

// D02P51 & D02P52: Session config & safety validator
struct InfSessionConfig {
    float temp = 0.7f, rep_pen = 1.15f, max_entropy = 2.5f, early_exit_p = 0.92f;
    uint32_t top_k = 8;
    ElasticDepth depth = ElasticDepth::NORMAL_50;
};

inline bool validate_session_config(const InfSessionConfig& s) {
    return std::isfinite(s.temp) && s.temp >= 0.0f && s.temp <= 5.0f &&
           s.rep_pen >= 1.0f && s.rep_pen <= 4.0f &&
           s.top_k >= 1 && s.top_k <= 64 &&
           s.early_exit_p > 0.5f && s.early_exit_p <= 1.0f;
}

// D02P53, D02P54, D02P55: Step output, Stats & Weight integrity guard
struct SingleStepOutput { uint32_t token_id; float entropy; bool abstained, early_exited; uint16_t layers_run; };
struct InferenceStats { uint32_t tokens = 0, early_exits = 0, abstains = 0; float peak_surprise = 0.0f; };

inline bool verify_weight_integrity(const void* data, size_t len, uint64_t expected_hash) {
    return data != nullptr && len > 0 && tr::d01::fnv1a_64(data, len) == expected_hash;
}

// D02P56–D02P60: Deterministic Inference Benchmarks & Domain02Lock
struct InfBenchResult { uint32_t ops; float checksum; bool passed; };

inline InfBenchResult run_bitlinear_bench() {
    uint8_t w[1] = {0b00110101}; float x[4] = {1.0f, 2.0f, 0.5f, 3.0f}, out[1] = {}, acc = 0.0f;
    for (uint32_t i = 0; i < 1000; ++i) { bitlinear_matvec(out, w, x, 1, 4, 1.0f); acc += out[0]; }
    return {1000, acc, std::fabs(acc - 2500.0f) < 1e-2f};
}

inline InfBenchResult run_madhava_rope_bench() {
    float v[4] = {1.0f, 0.0f, 0.0f, 1.0f};
    for (uint32_t i = 0; i < 1000; ++i) apply_rope_madhava(v, 4, 4, 1);
    float norm = v[0]*v[0] + v[1]*v[1] + v[2]*v[2] + v[3]*v[3];
    return {1000, norm, std::fabs(norm - 2.0f) < 0.05f};
}

inline InfBenchResult run_lora_mag_bench() {
    float A[4] = {1, 0, 0, 1}, B[4] = {2, 0, 0, 2}, x[2] = {1, 3}, out[2] = {10, 20}, tmp[2]{};
    LoRAAdapterView l{A, B, 2, 2.0f};
    apply_lora_delta(out, x, l, 2, 2, tmp); // scale=1.0 -> out = {12, 26}
    float lm[2] = {0, 0}, blended[2]{};
    mag_memory_blend(blended, out, lm, 0.5f, 2); // {6, 13}
    return {2, blended[0] + blended[1], std::fabs((blended[0] + blended[1]) - 19.0f) < 1e-4f};
}

inline bool domain02_full_lock() {
    return inf_a_self_test() && inf_b_self_test() &&
           run_bitlinear_bench().passed && run_madhava_rope_bench().passed && run_lora_mag_bench().passed;
}

} // namespace tr::d02
