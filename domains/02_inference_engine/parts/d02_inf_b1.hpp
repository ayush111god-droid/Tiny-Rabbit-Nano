#pragma once
#include <cstring>
#include "d02_inf_a2.hpp"

namespace tr::d02 {

// D02P21 & D02P22: 2-bit packed ternary {-1,0,+1} decode & multiplication-free BitLinear matvec
inline int8_t unpack_trit_2bit(const uint8_t* packed, size_t idx) {
    uint8_t code = static_cast<uint8_t>((packed[idx >> 2] >> ((idx & 3u) * 2u)) & 3u);
    return (code == 1u) ? int8_t(1) : ((code == 3u) ? int8_t(-1) : int8_t(0));
}

inline bool bitlinear_matvec(float* out, const uint8_t* w_packed, const float* x, uint32_t rows, uint32_t cols, float scale = 1.0f) {
    if (!out || !w_packed || !x || rows == 0 || cols == 0) return false;
    for (uint32_t r = 0; r < rows; ++r) {
        float acc = 0.0f;
        size_t base = static_cast<size_t>(r) * cols;
        for (uint32_t c = 0; c < cols; ++c) {
            int8_t t = unpack_trit_2bit(w_packed, base + c);
            if (t > 0) acc += x[c];
            else if (t < 0) acc -= x[c];
        }
        out[r] = acc * scale;
    }
    return true;
}

// D02P23 & D02P24: Sparse MoE top-2 micro-expert router
struct ExpertRoute { uint16_t id; float weight; };

inline bool route_top2_experts(const float* gate, uint16_t n_exp, ExpertRoute& r0, ExpertRoute& r1) {
    if (!gate || n_exp < 2) return false;
    uint16_t b0 = 0, b1 = 1;
    if (gate[b1] > gate[b0]) { b0 = 1; b1 = 0; }
    for (uint16_t i = 2; i < n_exp; ++i) {
        if (gate[i] > gate[b0]) { b1 = b0; b0 = i; }
        else if (gate[i] > gate[b1]) { b1 = i; }
    }
    float e0 = std::exp(gate[b0] - gate[b0]), e1 = std::exp(gate[b1] - gate[b0]);
    float s = e0 + e1;
    r0 = {b0, e0 / s}; r1 = {b1, e1 / s};
    return true;
}

// D02P25 & D02P26: MatFormer elastic depth selector
enum class ElasticDepth : uint8_t { REFLEX_25 = 25, NORMAL_50 = 50, CHINTAN_100 = 100 };
inline uint16_t active_layer_count(uint16_t total, ElasticDepth m) {
    uint16_t n = static_cast<uint16_t>((static_cast<uint32_t>(total) * static_cast<uint8_t>(m)) / 100u);
    return (n == 0 && total > 0) ? 1u : n;
}

// D02P27 & D02P28: Ring TinyKV & Causal GQA step
struct TinyKV {
    float *k = nullptr, *v = nullptr; uint32_t seq_len = 0, kv_dim = 0;
    float* k_at(uint32_t pos) const { return k + static_cast<size_t>(pos % seq_len) * kv_dim; }
    float* v_at(uint32_t pos) const { return v + static_cast<size_t>(pos % seq_len) * kv_dim; }
    void write(uint32_t pos, const float* kv_k, const float* kv_v) const {
        std::memcpy(k_at(pos), kv_k, kv_dim * sizeof(float));
        std::memcpy(v_at(pos), kv_v, kv_dim * sizeof(float));
    }
};

inline bool causal_gqa_step(float* out, const float* q, const TinyKV& kv, uint32_t pos, uint32_t dim, uint16_t nh, uint16_t nkvh, float* att) {
    if (!out || !q || !kv.k || !kv.v || !att || nh == 0 || nkvh == 0 || (dim % nh) != 0 || (nh % nkvh) != 0) return false;
    uint32_t hd = dim / nh, valid = (pos + 1u < kv.seq_len) ? (pos + 1u) : kv.seq_len;
    uint16_t mul = static_cast<uint16_t>(nh / nkvh);
    float inv_d = bakhshali_rsqrt(static_cast<float>(hd));
    for (uint16_t h = 0; h < nh; ++h) {
        const float* qh = q + static_cast<size_t>(h) * hd;
        uint16_t kvh = static_cast<uint16_t>(h / mul);
        for (uint32_t t = 0; t < valid; ++t) {
            uint32_t cp = (pos + 1u <= kv.seq_len) ? t : (pos + 1u - kv.seq_len + t);
            att[t] = dot_fp32(qh, kv.k_at(cp) + static_cast<size_t>(kvh) * hd, hd) * inv_d;
        }
        softmax_stable(att, valid);
        float* oh = out + static_cast<size_t>(h) * hd;
        std::memset(oh, 0, hd * sizeof(float));
        for (uint32_t t = 0; t < valid; ++t) {
            uint32_t cp = (pos + 1u <= kv.seq_len) ? t : (pos + 1u - kv.seq_len + t);
            const float* vh = kv.v_at(cp) + static_cast<size_t>(kvh) * hd;
            for (uint32_t i = 0; i < hd; ++i) oh[i] += att[t] * vh[i];
        }
    }
    return true;
}

// D02P29 & D02P30: LayerWeightsView & Complete FP32 Transformer Block
struct LayerWeightsView {
    const float *rms_att, *wq, *wk, *wv, *wo, *rms_ffn, *w1, *w3, *w2;
};

inline bool transformer_block_fp32(
    float* x, const LayerWeightsView& w, const TinyKV& kv, uint32_t pos,
    const ModelConfig& c, float* xb, float* q, float* k, float* v, float* hb, float* hb2, float* att
) {
    uint32_t hd = c.dim / c.n_heads, kvd = hd * c.n_kv_heads;
    if (!rmsnorm_fast(xb, x, w.rms_att, c.dim)) return false;
    matvec_fp32(q, w.wq, xb, c.dim, c.dim);
    matvec_fp32(k, w.wk, xb, kvd, c.dim);
    matvec_fp32(v, w.wv, xb, kvd, c.dim);
    apply_rope_madhava(q, c.dim, hd, pos);
    apply_rope_madhava(k, kvd, hd, pos);
    kv.write(pos, k, v);
    if (!causal_gqa_step(xb, q, kv, pos, c.dim, c.n_heads, c.n_kv_heads, att)) return false;
    matvec_fp32(q, w.wo, xb, c.dim, c.dim);
    residual_add(x, q, c.dim);
    if (!rmsnorm_fast(xb, x, w.rms_ffn, c.dim)) return false;
    matvec_fp32(hb, w.w1, xb, c.hidden_dim, c.dim);
    matvec_fp32(hb2, w.w3, xb, c.hidden_dim, c.dim);
    swiglu_layer(hb, hb, hb2, c.hidden_dim);
    matvec_fp32(xb, w.w2, hb, c.dim, c.hidden_dim);
    residual_add(x, xb, c.dim);
    return all_finite(x, c.dim);
}

} // namespace tr::d02
