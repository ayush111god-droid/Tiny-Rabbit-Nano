#pragma once
#include <cstring>
#include "d03_tok_b1.hpp"

namespace tr::d03 {

// D03P31: Mojibake-proof streaming UTF-8 detokenizer
template <size_t N>
struct StreamDetokenizer {
    uint8_t pending[4]{}; uint8_t plen = 0;
    uint8_t out[N]{}; size_t olen = 0;

    bool feed_byte(uint8_t b) {
        if (plen >= 4) plen = 0;
        pending[plen++] = b;
        uint8_t need = utf8_seq_len(pending[0]);
        if (need == 0) { plen = 0; return false; }
        if (plen < need) return true; // wait for rest of UTF-8 sequence
        uint32_t cp = 0; size_t used = 0;
        bool ok = utf8_decode_one(pending, plen, cp, used);
        if (ok && olen + plen <= N) { std::memcpy(out + olen, pending, plen); olen += plen; }
        plen = 0;
        return ok;
    }
    void clear() { plen = 0; olen = 0; }
};

// D03P32: TINY-MCP JSON-RPC balanced brace/quote guard
struct JsonTokenGuard {
    int32_t brace = 0, bracket = 0;
    bool in_str = false, esc = false;
    bool feed(uint8_t c) {
        if (in_str) {
            if (esc) { esc = false; return true; }
            if (c == '\\') { esc = true; return true; }
            if (c == '"') in_str = false;
            return true;
        }
        if (c == '"') { in_str = true; return true; }
        if (c == '{') ++brace; else if (c == '}') --brace;
        else if (c == '[') ++bracket; else if (c == ']') --bracket;
        return brace >= 0 && bracket >= 0;
    }
    bool balanced() const { return !in_str && brace == 0 && bracket == 0; }
};

// D03P33: UBRL 9-layer binary token frame validator
struct UbrlFrameGuard {
    bool started = false; uint16_t layer_mask = 0;
    bool feed(SutraToken t) {
        if (t.modality() == ModalityTag::UBRL_IMG && t.id() == TOK_UBRL_START) { started = true; layer_mask = 0; return true; }
        if (!started) return false;
        if (t.modality() == ModalityTag::UBRL_IMG && t.id() < 9u) { layer_mask |= static_cast<uint16_t>(1u << t.id()); return true; }
        return false;
    }
    bool has_draft_4() const { return (layer_mask & 0x0Fu) == 0x0Fu; }
    bool has_all_9() const { return (layer_mask & 0x1FFu) == 0x1FFu; }
};

// D03P34: Rolling stop-sequence matcher
template <size_t M>
struct StopSequenceMatcher {
    uint32_t pat[M]{}, win[M]{}; size_t seen = 0;
    void set_pattern(const uint32_t* p) { for (size_t i = 0; i < M; ++i) pat[i] = p[i]; seen = 0; }
    bool feed(uint32_t id) {
        for (size_t i = 0; i + 1 < M; ++i) win[i] = win[i + 1];
        win[M - 1] = id; ++seen;
        if (seen < M) return false;
        for (size_t i = 0; i < M; ++i) if (win[i] != pat[i]) return false;
        return true;
    }
};

// D03P35, D03P36, D03P37: TokenFilterMask, special suppression & compression ratio
struct TokenFilterMask { uint64_t deny = 0; void block(uint8_t id) { if (id < 64) deny |= (1ULL << id); } bool blocked(uint8_t id) const { return id < 64 && ((deny >> id) & 1ULL) != 0ULL; } };

inline void suppress_special_tokens(float* logits, uint32_t vocab, bool allow_eos = true) {
    if (!logits) return;
    if (TOK_PAD < vocab) logits[TOK_PAD] = -1e30f;
    if (TOK_BOS < vocab) logits[TOK_BOS] = -1e30f;
    if (TOK_UNK < vocab) logits[TOK_UNK] = -1e30f;
    if (!allow_eos && TOK_EOS < vocab) logits[TOK_EOS] = -1e30f;
}

inline float bytes_per_token(size_t raw_bytes, size_t tok_count) {
    return (tok_count > 0) ? (static_cast<float>(raw_bytes) / static_cast<float>(tok_count)) : 0.0f;
}

// D03P38, D03P39, D03P40: Memory-ID provenance citation tokens & self-test
inline SutraToken encode_mem_citation(uint32_t mem_id) { return SutraToken::make(ModalityTag::MEMORY, mem_id); }
inline bool is_valid_mem_citation(SutraToken t) { return t.modality() == ModalityTag::MEMORY && t.id() > 0; }

inline bool tok_b_self_test() {
    uint32_t l = 0, r = 0;
    return apply_sandhi_join(0x0905u, 0x0907u) == 0x090Fu && split_sandhi_candidates(0x090Fu, l, r) && l == 0x0905u && r == 0x0907u;
}

} // namespace tr::d03
