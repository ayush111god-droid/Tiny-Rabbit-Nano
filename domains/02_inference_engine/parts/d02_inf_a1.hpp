#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "../../01_core_architecture/parts/d01_core_a.hpp"

namespace tr::d02 {

// D02P01 & D02P02: DType & zero-malloc TensorView
enum class DType : uint8_t { FP32 = 1, FP16 = 2, Q8_0 = 3, Q4_0 = 4, BITNET_158 = 5 };

struct TensorView {
    const void* data = nullptr;
    uint32_t rows = 0, cols = 0;
    DType dtype = DType::FP32;
    size_t numel() const { return static_cast<size_t>(rows) * cols; }
    bool valid() const { return data != nullptr && rows > 0 && cols > 0; }
};

// D02P03 & D02P04: ModelConfig & budget validator
struct ModelConfig {
    uint32_t dim, hidden_dim, vocab_size, seq_len;
    uint16_t n_layers, n_heads, n_kv_heads;
};

inline bool validate_model_config(const ModelConfig& c, const tr::d01::AdaptiveBudget& b) {
    if (c.dim == 0 || c.hidden_dim == 0 || c.vocab_size == 0 || c.n_layers == 0) return false;
    if (c.n_heads == 0 || c.n_kv_heads == 0 || (c.dim % c.n_heads) != 0 || (c.n_heads % c.n_kv_heads) != 0) return false;
    return c.seq_len > 0 && c.seq_len <= b.max_ctx_tokens;
}

// D02P05 & D02P06: Ancient Bakhshali/Heron quadratic sqrt & rsqrt
inline float bakhshali_sqrt(float x) {
    if (x <= 0.0f) return 0.0f;
    float g = (x >= 1.0f) ? (x * 0.5f) : 0.5f;
    for (int i = 0; i < 6; ++i) g = 0.5f * (g + x / g);
    return g;
}

inline float bakhshali_rsqrt(float x) {
    float s = bakhshali_sqrt(x);
    return (s > 1e-12f) ? (1.0f / s) : 0.0f;
}

// D02P07 & D02P08: Madhava (Kerala School) range-reduced sin & cos series
inline float madhava_reduce(float x) {
    constexpr float TWO_PI = 6.28318530718f;
    constexpr float PI = 3.14159265359f;
    int k = static_cast<int>(x / TWO_PI);
    x -= static_cast<float>(k) * TWO_PI;
    if (x > PI) x -= TWO_PI;
    if (x < -PI) x += TWO_PI;
    return x;
}

inline float madhava_sin(float x) {
    x = madhava_reduce(x);
    float x2 = x * x, term = x, sum = x;
    for (int n = 1; n <= 6; ++n) {
        term *= -x2 / static_cast<float>((2 * n) * (2 * n + 1));
        sum += term;
    }
    return sum;
}

inline float madhava_cos(float x) {
    x = madhava_reduce(x);
    float x2 = x * x, term = 1.0f, sum = 1.0f;
    for (int n = 1; n <= 6; ++n) {
        term *= -x2 / static_cast<float>((2 * n - 1) * (2 * n));
        sum += term;
    }
    return sum;
}

// D02P09 & D02P10: RMSNorm (Bakhshali) & SwiGLU
inline bool rmsnorm_fast(float* out, const float* x, const float* w, uint32_t n, float eps = 1e-5f) {
    if (!out || !x || !w || n == 0) return false;
    float ss = 0.0f;
    for (uint32_t i = 0; i < n; ++i) ss += x[i] * x[i];
    float scale = bakhshali_rsqrt(ss / static_cast<float>(n) + eps);
    for (uint32_t i = 0; i < n; ++i) out[i] = x[i] * scale * w[i];
    return true;
}

inline float silu_fast(float x) { return x / (1.0f + std::exp(-x)); }

inline bool swiglu_layer(float* out, const float* gate, const float* up, uint32_t n) {
    if (!out || !gate || !up || n == 0) return false;
    for (uint32_t i = 0; i < n; ++i) out[i] = silu_fast(gate[i]) * up[i];
    return true;
}

} // namespace tr::d02
