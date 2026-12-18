#pragma once
#include "d03_tok_c1.hpp"

namespace tr::d03 {

// D03P51 & D03P52: VocabStats & Control-Byte Sanitizer (prevents UART/terminal injection)
struct VocabStats { uint64_t encoded = 0, decoded = 0, utf8_errs = 0, merges = 0; };

inline size_t sanitize_control_bytes(const uint8_t* in, size_t len, uint8_t* out, size_t max_out) {
    if (!in || !out) return 0;
    size_t w = 0;
    for (size_t i = 0; i < len && w < max_out; ++i) {
        uint8_t c = in[i];
        if (c >= 0x20u || c == '\n' || c == '\t') out[w++] = c;
    }
    return w;
}

// D03P53: Vocabulary bounds verifier
inline bool is_valid_token_range(const uint32_t* ids, size_t n, uint32_t vocab_size) {
    if (!ids || vocab_size == 0) return false;
    for (size_t i = 0; i < n; ++i) if (ids[i] >= vocab_size) return false;
    return true;
}

// D03P54 & D03P55: Lossless SutraToken stream varint serializer / deserializer
inline size_t pack_token_stream_varint(const SutraToken* toks, size_t n, uint8_t* out, size_t max_out) {
    if (!toks || !out) return 0;
    size_t pos = 0;
    for (size_t i = 0; i < n; ++i) {
        uint8_t tmp[5]{}; uint8_t sz = pack_varint_u32(toks[i].raw, tmp);
        if (pos + sz > max_out) return 0;
        std::memcpy(out + pos, tmp, sz); pos += sz;
    }
    return pos;
}

inline size_t unpack_token_stream_varint(const uint8_t* in, size_t len, SutraToken* out, size_t max_out) {
    if (!in || !out) return 0;
    size_t pos = 0, n = 0;
    while (pos < len && n < max_out) {
        uint32_t v = 0; size_t u = 0;
        if (!unpack_varint_u32(in + pos, len - pos, v, u)) return 0;
        out[n++] = {v}; pos += u;
    }
    return n;
}

// D03P56–D03P60: Deterministic Token Benchmarks & Domain03Lock
struct TokBenchResult { uint32_t ops; uint64_t checksum; bool passed; };

inline TokBenchResult run_utf8_devanagari_bench() {
    uint64_t acc = 0; uint8_t b[4]{}; uint32_t cp = 0; size_t u = 0;
    for (uint32_t i = 0; i < 1000; ++i) {
        uint8_t n = utf8_encode_one(0x0915u + (i % 16u), b);
        if (utf8_decode_one(b, n, cp, u)) acc += cp;
    }
    return {1000, acc, acc > 2000000ULL};
}

inline TokBenchResult run_bpe_varint_bench() {
    SutraToken in[2] = {SutraToken::make(ModalityTag::TEXT, 42), SutraToken::make(ModalityTag::UBRL_IMG, 7)};
    uint8_t buf[16]{}; SutraToken out[2]{}; uint64_t acc = 0;
    for (uint32_t i = 0; i < 1000; ++i) {
        size_t sz = pack_token_stream_varint(in, 2, buf, 16);
        size_t cnt = unpack_token_stream_varint(buf, sz, out, 2);
        if (cnt == 2 && out[0].id() == 42 && out[1].modality() == ModalityTag::UBRL_IMG) acc += sz;
    }
    return {1000, acc, acc >= 5000ULL};
}

inline TokBenchResult run_prefix_sink_bench() {
    uint32_t a[4] = {1, 2, 3, 4}, b[4] = {1, 2, 3, 9};
    auto pm = common_prefix_len(a, 4, b, 4);
    auto ws = compute_sink_window(500, 256, 4);
    bool ok = (pm.shared_tokens == 3 && ws.sink_keep == 4 && ws.tail_len == 252);
    return {2, pm.shared_tokens + ws.tail_len, ok};
}

inline bool domain03_full_lock() {
    return tok_a_self_test() && tok_b_self_test() &&
           run_utf8_devanagari_bench().passed && run_bpe_varint_bench().passed && run_prefix_sink_bench().passed;
}

} // namespace tr::d03
