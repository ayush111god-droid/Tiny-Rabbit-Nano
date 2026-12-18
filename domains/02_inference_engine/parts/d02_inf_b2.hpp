#pragma once
#include "d02_inf_b1.hpp"

namespace tr::d02 {

// D02P31: Deterministic zero-dependency XorShift64 PRNG
struct XorShift64 {
    uint64_t state = 0x9E3779B97F4A7C15ULL;
    uint64_t next_u64() {
        uint64_t x = state ? state : 1ULL;
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        return state = x;
    }
    float next_f32() { return static_cast<float>(next_u64() >> 40) / static_cast<float>(1ULL << 24); }
};

// D02P32 & D02P33: Temperature scaling & Repetition penalty
inline void apply_temperature(float* logits, uint32_t n, float temp) {
    if (!logits || n == 0 || temp <= 1e-4f) return;
    float inv = 1.0f / temp;
    for (uint32_t i = 0; i < n; ++i) logits[i] *= inv;
}

inline void apply_repetition_penalty(float* logits, uint32_t vocab, const uint32_t* recent, uint32_t n_rec, float pen) {
    if (!logits || !recent || pen <= 1.0f) return;
    for (uint32_t i = 0; i < n_rec; ++i) {
        uint32_t id = recent[i];
        if (id < vocab) logits[id] = (logits[id] > 0.0f) ? (logits[id] / pen) : (logits[id] * pen);
    }
}

// D02P34: Zero-malloc Top-K categorical sampler (up to K=16)
inline uint32_t sample_topk(const float* logits, uint32_t vocab, uint32_t k, XorShift64& rng) {
    if (!logits || vocab == 0) return 0;
    if (k <= 1 || k > vocab) return argmax_token(logits, vocab);
    if (k > 16) k = 16;
    uint32_t idx[16]{}; float val[16]{};
    for (uint32_t i = 0; i < k; ++i) { idx[i] = 0; val[i] = -1e30f; }
    for (uint32_t v = 0; v < vocab; ++v) {
        if (logits[v] > val[k - 1]) {
            uint32_t pos = k - 1;
            while (pos > 0 && logits[v] > val[pos - 1]) { val[pos] = val[pos - 1]; idx[pos] = idx[pos - 1]; --pos; }
            val[pos] = logits[v]; idx[pos] = v;
        }
    }
    softmax_stable(val, k);
    float r = rng.next_f32(), cdf = 0.0f;
    for (uint32_t i = 0; i < k; ++i) { cdf += val[i]; if (r <= cdf) return idx[i]; }
    return idx[0];
}

// D02P35, D02P36, D02P37: StopCriteria, should_stop & Embedding lookup
struct StopCriteria { uint32_t eos_id = 2; uint32_t max_steps = 128; bool stop_on_nan = true; };

inline bool should_stop(uint32_t tok, uint32_t step, const float* logits, uint32_t vocab, const StopCriteria& sc) {
    if (tok == sc.eos_id || step >= sc.max_steps) return true;
    return sc.stop_on_nan && logits && !all_finite(logits, vocab);
}

inline bool embed_lookup(float* out, const float* table, uint32_t tok, uint32_t dim, uint32_t vocab) {
    if (!out || !table || tok >= vocab || dim == 0) return false;
    std::memcpy(out, table + static_cast<size_t>(tok) * dim, dim * sizeof(float));
    return true;
}

// D02P38 & D02P39: Shannon Entropy & VIVEKA-ABSTAIN uncertainty trigger
inline float compute_entropy(const float* probs, uint32_t n) {
    float h = 0.0f;
    for (uint32_t i = 0; i < n; ++i) if (probs[i] > 1e-9f) h -= probs[i] * std::log(probs[i]);
    return h;
}

inline bool uncertainty_abstain(const float* probs, uint32_t n, float max_entropy) {
    return compute_entropy(probs, n) > max_entropy;
}

// D02P40: Inf-B self-test
inline bool inf_b_self_test() {
    uint8_t w[1] = {0b00110101}; // [+1, +1, -1, 0]
    float x[4] = {2.0f, 3.0f, 1.0f, 9.0f}, out[1] = {};
    return bitlinear_matvec(out, w, x, 1, 4, 1.0f) && std::fabs(out[0] - 4.0f) < 1e-5f;
}

} // namespace tr::d02
