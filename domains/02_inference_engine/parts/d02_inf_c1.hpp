#pragma once
#include "d02_inf_b2.hpp"
#include "../../01_core_architecture/parts/d01_core_b.hpp"

namespace tr::d02 {

// D02P41: O(1)-RAM linear-time state recurrence (RWKV/SSM style)
struct LinearStateSlot {
    float state[16]{};
    float decay = 0.9f;
    void update(const float* in, uint32_t n) {
        if (!in) return;
        uint32_t lim = (n < 16u) ? n : 16u;
        for (uint32_t i = 0; i < lim; ++i) state[i] = decay * state[i] + (1.0f - decay) * in[i];
    }
};

// D02P42 & D02P43: Titans Surprise Gate & MAG (Memory-As-Gate) blend
struct TitansSurpriseGate {
    float threshold = 0.25f;
    float score(const float* pred, const float* obs, uint32_t n) const {
        if (!pred || !obs || n == 0) return 0.0f;
        float acc = 0.0f;
        for (uint32_t i = 0; i < n; ++i) { float d = pred[i] - obs[i]; acc += d * d; }
        return bakhshali_sqrt(acc / static_cast<float>(n));
    }
    bool should_memorize(const float* pred, const float* obs, uint32_t n) const {
        return score(pred, obs, n) >= threshold;
    }
};

inline bool mag_memory_blend(float* out, const float* short_mem, const float* long_mem, float gate_alpha, uint32_t n) {
    if (!out || !short_mem || !long_mem || n == 0 || gate_alpha < 0.0f || gate_alpha > 1.0f) return false;
    for (uint32_t i = 0; i < n; ++i) out[i] = (1.0f - gate_alpha) * short_mem[i] + gate_alpha * long_mem[i];
    return true;
}

// D02P44 & D02P45: Logit bias & Panini-Backus grammar-constrained sampler
inline void apply_logit_bias(float* logits, uint32_t vocab, uint32_t tok, float bias) {
    if (logits && tok < vocab) logits[tok] += bias;
}

template <size_t MAX_EDGES>
inline uint32_t panini_constrained_sample(float* logits, uint32_t vocab, const tr::d01::PaniniFsm<MAX_EDGES>& fsm, XorShift64& rng) {
    uint8_t lim = (vocab > 64u) ? 64u : static_cast<uint8_t>(vocab);
    fsm.mask_logits(logits, lim);
    return sample_topk(logits, vocab, 4, rng);
}

// D02P46 & D02P47: Prefill tracker & Early-Exit confidence check
struct PromptPrefillState { uint32_t prefill_toks = 0, decode_toks = 0, abstains = 0; };

inline bool early_exit_ready(const float* probs, uint32_t n, float conf_thresh = 0.92f) {
    if (!probs || n == 0) return false;
    float mx = probs[0];
    for (uint32_t i = 1; i < n; ++i) if (probs[i] > mx) mx = probs[i];
    return mx >= conf_thresh;
}

// D02P48 & D02P49: Continual LoRA Adapter on top of frozen 1.58-bit weights
struct LoRAAdapterView { const float* A; const float* B; uint16_t rank; float alpha; };

inline bool apply_lora_delta(float* out, const float* x, const LoRAAdapterView& l, uint32_t in_d, uint32_t out_d, float* tmp_r) {
    if (!out || !x || !l.A || !l.B || !tmp_r || l.rank == 0 || in_d == 0 || out_d == 0) return false;
    float scale = l.alpha / static_cast<float>(l.rank);
    for (uint16_t r = 0; r < l.rank; ++r) tmp_r[r] = dot_fp32(l.A + static_cast<size_t>(r) * in_d, x, in_d);
    for (uint32_t o = 0; o < out_d; ++o) out[o] += scale * dot_fp32(l.B + static_cast<size_t>(o) * l.rank, tmp_r, l.rank);
    return true;
}

// D02P50: Symmetric int8 activation quantizer
inline float quantize_act_i8(int8_t* dst, const float* src, uint32_t n) {
    if (!dst || !src || n == 0) return 0.0f;
    float amax = 0.0f;
    for (uint32_t i = 0; i < n; ++i) { float a = std::fabs(src[i]); if (a > amax) amax = a; }
    float scale = (amax > 1e-8f) ? (amax / 127.0f) : 1.0f;
    for (uint32_t i = 0; i < n; ++i) {
        int v = static_cast<int>(std::round(src[i] / scale));
        dst[i] = static_cast<int8_t>((v > 127) ? 127 : ((v < -127) ? -127 : v));
    }
    return scale;
}

} // namespace tr::d02
