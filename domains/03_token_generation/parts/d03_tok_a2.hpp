#pragma once
#include "d03_tok_a1.hpp"

namespace tr::d03 {

// D03P11 & D03P12: Static zero-malloc BPE Merge Table
struct BpeMergeRule { uint32_t left, right, merged; };

template <size_t MAX_MERGES>
struct BpeVocabTable {
    BpeMergeRule rules[MAX_MERGES]{};
    size_t count = 0;
    bool add_merge(uint32_t l, uint32_t r, uint32_t m) {
        if (count >= MAX_MERGES) return false;
        rules[count++] = {l, r, m}; return true;
    }
    bool find_merge(uint32_t l, uint32_t r, uint32_t& out_m) const {
        for (size_t i = 0; i < count; ++i)
            if (rules[i].left == l && rules[i].right == r) { out_m = rules[i].merged; return true; }
        return false;
    }
};

// D03P13, D03P14, D03P15: Byte encode, in-place BPE merge & decode
inline size_t byte_encode(const uint8_t* bytes, size_t len, uint32_t* out, size_t max_out) {
    if (!bytes || !out) return 0;
    size_t n = (len < max_out) ? len : max_out;
    for (size_t i = 0; i < n; ++i) out[i] = TOK_BYTE_OFFSET + bytes[i];
    return n;
}

template <size_t MAX_MERGES>
inline size_t apply_bpe_merges(uint32_t* ids, size_t n, const BpeVocabTable<MAX_MERGES>& vocab) {
    if (!ids || n < 2) return n;
    bool changed = true;
    while (changed && n >= 2) {
        changed = false;
        for (size_t i = 0; i + 1 < n; ++i) {
            uint32_t m = 0;
            if (vocab.find_merge(ids[i], ids[i + 1], m)) {
                ids[i] = m;
                for (size_t j = i + 1; j + 1 < n; ++j) ids[j] = ids[j + 1];
                --n; changed = true; break;
            }
        }
    }
    return n;
}

inline bool byte_decode_id(uint32_t id, uint8_t& out_byte) {
    if (id < TOK_BYTE_OFFSET || id >= TOK_BYTE_OFFSET + 256u) return false;
    out_byte = static_cast<uint8_t>(id - TOK_BYTE_OFFSET);
    return true;
}

// D03P16 & D03P17: Bounded TokenStream & modality counter
template <size_t N>
struct TokenStream {
    SutraToken buf[N]{};
    size_t len = 0;
    bool truncated = false;
    bool push(SutraToken t) { if (len >= N) { truncated = true; return false; } buf[len++] = t; return true; }
    void clear() { len = 0; truncated = false; }
    size_t count_modality(ModalityTag m) const {
        size_t c = 0; for (size_t i = 0; i < len; ++i) if (buf[i].modality() == m) ++c; return c;
    }
};

// D03P18 & D03P19: Compact LEB128 varint pack/unpack for SD token-graph storage
inline uint8_t pack_varint_u32(uint32_t v, uint8_t out[5]) {
    uint8_t n = 0;
    do {
        uint8_t b = static_cast<uint8_t>(v & 0x7Fu);
        v >>= 7;
        if (v != 0) b |= 0x80u;
        out[n++] = b;
    } while (v != 0 && n < 5);
    return n;
}

inline bool unpack_varint_u32(const uint8_t* in, size_t len, uint32_t& out, size_t& used) {
    if (!in || len == 0) return false;
    uint32_t v = 0; uint8_t shift = 0;
    for (size_t i = 0; i < len && i < 5; ++i) {
        v |= static_cast<uint32_t>(in[i] & 0x7Fu) << shift;
        if ((in[i] & 0x80u) == 0) { out = v; used = i + 1; return true; }
        shift += 7;
    }
    return false;
}

// D03P20: Tok-A self-test
inline bool tok_a_self_test() {
    uint8_t b[4]{}; uint8_t n = utf8_encode_one(0x0915u, b); // Devanagari 'क'
    uint32_t cp = 0; size_t u = 0;
    return n == 3 && utf8_decode_one(b, n, cp, u) && cp == 0x0915u && is_devanagari(cp);
}

} // namespace tr::d03
