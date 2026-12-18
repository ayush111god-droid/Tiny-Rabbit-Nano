#pragma once
#include "d02_inf_a1.hpp"

namespace tr::d02 {

// D02P11: RoPE positional rotation powered by Madhava sin/cos
inline bool apply_rope_madhava(float* vec, uint32_t dim, uint32_t head_dim, uint32_t pos) {
    if (!vec || dim == 0 || head_dim < 2 || (head_dim & 1u) != 0 || (dim % head_dim) != 0) return false;
    for (uint32_t i = 0; i < dim; i += 2) {
        uint32_t hd = i % head_dim;
        float freq = 1.0f / std::pow(10000.0f, static_cast<float>(hd) / static_cast<float>(head_dim));
        float angle = static_cast<float>(pos) * freq;
        float c = madhava_cos(angle), s = madhava_sin(angle);
        float v0 = vec[i], v1 = vec[i + 1];
        vec[i]     = v0 * c - v1 * s;
        vec[i + 1] = v0 * s + v1 * c;
    }
    return true;
}

// D02P12, D02P13, D02P14: Dot, MatVec & Residual Add
inline float dot_fp32(const float* a, const float* b, uint32_t n) {
    float s = 0.0f;
    for (uint32_t i = 0; i < n; ++i) s += a[i] * b[i];
    return s;
}

inline bool matvec_fp32(float* out, const float* w, const float* x, uint32_t rows, uint32_t cols) {
    if (!out || !w || !x || rows == 0 || cols == 0) return false;
    for (uint32_t r = 0; r < rows; ++r) out[r] = dot_fp32(w + static_cast<size_t>(r) * cols, x, cols);
    return true;
}

inline void residual_add(float* dst, const float* src, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) dst[i] += src[i];
}

// D02P15 & D02P16: Stable Softmax & Greedy Argmax
inline bool softmax_stable(float* x, uint32_t n) {
    if (!x || n == 0) return false;
    float mx = x[0];
    for (uint32_t i = 1; i < n; ++i) if (x[i] > mx) mx = x[i];
    float sum = 0.0f;
    for (uint32_t i = 0; i < n; ++i) { x[i] = std::exp(x[i] - mx); sum += x[i]; }
    if (sum <= 0.0f) return false;
    for (uint32_t i = 0; i < n; ++i) x[i] /= sum;
    return true;
}

inline uint32_t argmax_token(const float* logits, uint32_t vocab) {
    uint32_t best = 0;
    for (uint32_t i = 1; i < vocab; ++i) if (logits[i] > logits[best]) best = i;
    return best;
}

// D02P17: VajraArena-backed activation scratch
struct ScratchWorkspace {
    float *x = nullptr, *xb = nullptr, *hb = nullptr, *logits = nullptr;
    bool init(tr::d01::VajraArena& a, uint32_t dim, uint32_t hidden, uint32_t vocab) {
        x = static_cast<float*>(a.alloc_aligned(dim * sizeof(float), 8));
        xb = static_cast<float*>(a.alloc_aligned(dim * sizeof(float), 8));
        hb = static_cast<float*>(a.alloc_aligned(hidden * sizeof(float), 8));
        logits = static_cast<float*>(a.alloc_aligned(vocab * sizeof(float), 8));
        return x && xb && hb && logits;
    }
};

// D02P18 & D02P19: Finite Activation Guard & StreamingWeightCursor
inline bool all_finite(const float* v, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) if (!std::isfinite(v[i])) return false;
    return true;
}

struct StreamingWeightCursor {
    uint64_t bytes_read = 0, psram_cap = 3584u * 1024u; // 3.5 MiB ESP32 cap
    bool can_load_chunk(uint32_t chunk_bytes) const { return chunk_bytes > 0 && (bytes_read + chunk_bytes) <= psram_cap; }
    bool consume(uint32_t chunk_bytes) { if (!can_load_chunk(chunk_bytes)) return false; bytes_read += chunk_bytes; return true; }
    void reset() { bytes_read = 0; }
};

// D02P20: Inf-A structural self-test
inline bool inf_a_self_test() {
    float s = madhava_sin(1.0f), c = madhava_cos(1.0f);
    return std::fabs((s * s + c * c) - 1.0f) < 1e-4f && std::fabs(bakhshali_sqrt(16.0f) - 4.0f) < 1e-5f;
}

} // namespace tr::d02
