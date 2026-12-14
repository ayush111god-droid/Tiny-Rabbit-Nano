#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cmath>
#include "tr_quant_kernels.hpp"

namespace tr {

struct KVCache {
    float*   k_buf;
    float*   v_buf;
    uint16_t n_layers;
    uint32_t seq_len;
    uint32_t kv_dim;

    bool init(float* k_mem, float* v_mem, uint16_t layers, uint32_t max_seq, uint32_t kvd) {
        if (!k_mem || !v_mem || layers == 0 || max_seq == 0 || kvd == 0) return false;
        k_buf = k_mem; v_buf = v_mem;
        n_layers = layers; seq_len = max_seq; kv_dim = kvd;
        clear();
        return true;
    }

    void clear() {
        size_t total = static_cast<size_t>(n_layers) * seq_len * kv_dim;
        if (k_buf) std::memset(k_buf, 0, total * sizeof(float));
        if (v_buf) std::memset(v_buf, 0, total * sizeof(float));
    }

    float* k_slot(uint16_t layer, uint32_t pos) const {
        return k_buf + (static_cast<size_t>(layer) * seq_len + (pos % seq_len)) * kv_dim;
    }

    float* v_slot(uint16_t layer, uint32_t pos) const {
        return v_buf + (static_cast<size_t>(layer) * seq_len + (pos % seq_len)) * kv_dim;
    }

    bool write(uint16_t layer, uint32_t pos, const float* k_vec, const float* v_vec) {
        if (!k_buf || !v_buf || !k_vec || !v_vec || layer >= n_layers) return false;
        std::memcpy(k_slot(layer, pos), k_vec, kv_dim * sizeof(float));
        std::memcpy(v_slot(layer, pos), v_vec, kv_dim * sizeof(float));
        return true;
    }

    uint32_t valid_len(uint32_t pos) const {
        uint32_t count = pos + 1u;
        return (count < seq_len) ? count : seq_len;
    }
};

inline bool gqa_attention(
    float* out, const float* q, const KVCache& kv,
    uint16_t layer, uint32_t pos, uint32_t dim,
    uint16_t n_heads, uint16_t n_kv_heads, float* att_scratch
) {
    if (!out || !q || !att_scratch || !kv.k_buf || !kv.v_buf) return false;
    if (layer >= kv.n_layers || n_heads == 0 || n_kv_heads == 0) return false;
    if ((dim % n_heads) != 0 || (n_heads % n_kv_heads) != 0) return false;

    uint32_t head_dim = dim / n_heads;
    if (head_dim * n_kv_heads != kv.kv_dim) return false;

    uint16_t kv_mul = static_cast<uint16_t>(n_heads / n_kv_heads);
    uint32_t n_valid = kv.valid_len(pos);
    float inv_sqrt_d = 1.0f / std::sqrt(static_cast<float>(head_dim));

    for (uint16_t h = 0; h < n_heads; ++h) {
        const float* qh = q + static_cast<size_t>(h) * head_dim;
        uint16_t kvh = static_cast<uint16_t>(h / kv_mul);

        for (uint32_t t = 0; t < n_valid; ++t) {
            uint32_t cpos = (pos + 1u <= kv.seq_len) ? t : (pos + 1u - kv.seq_len + t);
            const float* kh = kv.k_slot(layer, cpos) + static_cast<size_t>(kvh) * head_dim;
            float dot = 0.0f;
            for (uint32_t i = 0; i < head_dim; ++i) dot += qh[i] * kh[i];
            att_scratch[t] = dot * inv_sqrt_d;
        }

        softmax(att_scratch, n_valid);

        float* oh = out + static_cast<size_t>(h) * head_dim;
        std::memset(oh, 0, head_dim * sizeof(float));
        for (uint32_t t = 0; t < n_valid; ++t) {
            uint32_t cpos = (pos + 1u <= kv.seq_len) ? t : (pos + 1u - kv.seq_len + t);
            const float* vh = kv.v_slot(layer, cpos) + static_cast<size_t>(kvh) * head_dim;
            float a = att_scratch[t];
            for (uint32_t i = 0; i < head_dim; ++i) oh[i] += a * vh[i];
        }
    }
    return true;
}

} // namespace tr
