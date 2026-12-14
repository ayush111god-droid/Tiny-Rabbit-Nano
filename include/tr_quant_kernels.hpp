#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>

namespace tr {

inline void rmsnorm(float* out, const float* x, const float* w, size_t n, float eps = 1e-5f) {
    if (!out || !x || !w || n == 0) return;
    float ss = 0.0f;
    for (size_t i = 0; i < n; ++i) ss += x[i] * x[i];
    float inv_rms = 1.0f / std::sqrt(ss / static_cast<float>(n) + eps);
    for (size_t i = 0; i < n; ++i) out[i] = w[i] * (x[i] * inv_rms);
}

inline void softmax(float* x, size_t n) {
    if (!x || n == 0) return;
    float max_v = x[0];
    for (size_t i = 1; i < n; ++i) if (x[i] > max_v) max_v = x[i];
    float sum = 0.0f;
    for (size_t i = 0; i < n; ++i) { x[i] = std::exp(x[i] - max_v); sum += x[i]; }
    float inv = (sum > 0.0f) ? (1.0f / sum) : 0.0f;
    for (size_t i = 0; i < n; ++i) x[i] *= inv;
}

inline void apply_rope(float* vec, size_t head_dim, uint32_t pos, float theta = 10000.0f) {
    if (!vec || head_dim < 2) return;
    for (size_t i = 0; i + 1 < head_dim; i += 2) {
        float freq = 1.0f / std::pow(theta, static_cast<float>(i) / static_cast<float>(head_dim));
        float ang  = static_cast<float>(pos) * freq;
        float c = std::cos(ang), s = std::sin(ang);
        float v0 = vec[i], v1 = vec[i + 1];
        vec[i]     = v0 * c - v1 * s;
        vec[i + 1] = v0 * s + v1 * c;
    }
}

inline void swiglu(float* hb, const float* hb2, size_t n) {
    if (!hb || !hb2) return;
    for (size_t i = 0; i < n; ++i) {
        float v = hb[i];
        hb[i] = (v / (1.0f + std::exp(-v))) * hb2[i];
    }
}

inline void matmul_fp32(float* out, const float* x, const float* w, size_t in_dim, size_t out_dim) {
    for (size_t r = 0; r < out_dim; ++r) {
        const float* wr = w + r * in_dim;
        float acc = 0.0f;
        for (size_t c = 0; c < in_dim; ++c) acc += wr[c] * x[c];
        out[r] = acc;
    }
}

inline void quantize_q8_0(const float* src, int8_t* dst, float* scales, size_t count, size_t gs) {
    size_t groups = count / gs;
    for (size_t g = 0; g < groups; ++g) {
        const float* p = src + g * gs;
        float amax = 0.0f;
        for (size_t i = 0; i < gs; ++i) { float a = std::fabs(p[i]); if (a > amax) amax = a; }
        float sc = (amax > 0.0f) ? (amax / 127.0f) : 1.0f;
        scales[g] = sc;
        float inv = 1.0f / sc;
        int8_t* q = dst + g * gs;
        for (size_t i = 0; i < gs; ++i) {
            int v = static_cast<int>(std::round(p[i] * inv));
            q[i] = static_cast<int8_t>(v > 127 ? 127 : (v < -127 ? -127 : v));
        }
    }
}

inline void matmul_q8_0(float* out, const float* x, const int8_t* wq, const float* scales,
                        size_t in_dim, size_t out_dim, size_t gs) {
    size_t gpr = in_dim / gs;
    for (size_t r = 0; r < out_dim; ++r) {
        float acc = 0.0f;
        const int8_t* wr = wq + r * in_dim;
        const float*  sr = scales + r * gpr;
        for (size_t g = 0; g < gpr; ++g) {
            float gsum = 0.0f;
            const int8_t* wg = wr + g * gs;
            const float*  xg = x + g * gs;
            for (size_t i = 0; i < gs; ++i) gsum += static_cast<float>(wg[i]) * xg[i];
            acc += gsum * sr[g];
        }
        out[r] = acc;
    }
}

inline void pack_q4_0(const float* src, uint8_t* dst, float* scales, size_t count, size_t gs) {
    size_t groups = count / gs;
    for (size_t g = 0; g < groups; ++g) {
        const float* p = src + g * gs;
        float amax = 0.0f;
        for (size_t i = 0; i < gs; ++i) { float a = std::fabs(p[i]); if (a > amax) amax = a; }
        float sc = (amax > 0.0f) ? (amax / 7.0f) : 1.0f;
        scales[g] = sc;
        float inv = 1.0f / sc;
        uint8_t* out = dst + (g * gs) / 2;
        for (size_t i = 0; i < gs; i += 2) {
            int q0 = static_cast<int>(std::round(p[i] * inv));
            int q1 = static_cast<int>(std::round(p[i + 1] * inv));
            q0 = q0 > 7 ? 7 : (q0 < -7 ? -7 : q0);
            q1 = q1 > 7 ? 7 : (q1 < -7 ? -7 : q1);
            out[i / 2] = static_cast<uint8_t>(((q0 + 8) & 0x0F) | (((q1 + 8) & 0x0F) << 4));
        }
    }
}

inline void matmul_q4_0(float* out, const float* x, const uint8_t* wq, const float* scales,
                        size_t in_dim, size_t out_dim, size_t gs) {
    size_t gpr = in_dim / gs;
    for (size_t r = 0; r < out_dim; ++r) {
        float acc = 0.0f;
        const uint8_t* wr = wq + (r * in_dim) / 2;
        const float*   sr = scales + r * gpr;
        for (size_t g = 0; g < gpr; ++g) {
            float gsum = 0.0f;
            const uint8_t* wg = wr + (g * gs) / 2;
            const float*   xg = x + g * gs;
            for (size_t i = 0; i < gs; i += 2) {
                uint8_t b = wg[i / 2];
                int q0 = static_cast<int>(b & 0x0Fu) - 8;
                int q1 = static_cast<int>((b >> 4) & 0x0Fu) - 8;
                gsum += static_cast<float>(q0) * xg[i] + static_cast<float>(q1) * xg[i + 1];
            }
            acc += gsum * sr[g];
        }
        out[r] = acc;
    }
}

inline void pack_ternary_158(const int8_t* trits, uint8_t* dst, size_t count) {
    for (size_t i = 0; i < count; i += 4) {
        uint8_t b = 0;
        for (size_t k = 0; k < 4 && (i + k) < count; ++k) {
            uint8_t code = (trits[i + k] > 0) ? 1u : ((trits[i + k] < 0) ? 2u : 0u);
            b |= static_cast<uint8_t>(code << (k * 2));
        }
        dst[i / 4] = b;
    }
}

inline void matmul_ternary_158(float* out, const float* x, const uint8_t* wt, const float* row_scales,
                               size_t in_dim, size_t out_dim) {
    size_t bpr = (in_dim + 3) / 4;
    for (size_t r = 0; r < out_dim; ++r) {
        const uint8_t* wr = wt + r * bpr;
        float acc = 0.0f;
        for (size_t c = 0; c < in_dim; c += 4) {
            uint8_t b = wr[c / 4];
            for (size_t k = 0; k < 4 && (c + k) < in_dim; ++k) {
                uint8_t code = (b >> (k * 2)) & 0x03u;
                if (code == 1u) acc += x[c + k];
                else if (code == 2u) acc -= x[c + k];
            }
        }
        out[r] = acc * (row_scales ? row_scales[r] : 1.0f);
    }
}

} // namespace tr
