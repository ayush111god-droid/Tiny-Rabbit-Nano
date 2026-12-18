#pragma once
#include "d03_tok_a2.hpp"

namespace tr::d03 {

// D03P21, D03P22, D03P23: Panini Savarna-Dirgha & Guna Sandhi join/split (Devanagari vowels)
struct SandhiRule { uint32_t l, r, joined; };

inline uint32_t apply_sandhi_join(uint32_t l, uint32_t r) {
    // अ(0905)+अ(0905)->आ(0906), अ+इ(0907)->ए(090F), अ+उ(0909)->ओ(0913), इ+इ->ई(0908), उ+उ->ऊ(090A)
    if (l == 0x0905u && (r == 0x0905u || r == 0x0906u)) return 0x0906u;
    if ((l == 0x0905u || l == 0x0906u) && (r == 0x0907u || r == 0x0908u)) return 0x090Fu;
    if ((l == 0x0905u || l == 0x0906u) && (r == 0x0909u || r == 0x090Au)) return 0x0913u;
    if (l == 0x0907u && r == 0x0907u) return 0x0908u;
    if (l == 0x0909u && r == 0x0909u) return 0x090Au;
    return 0u;
}

inline bool split_sandhi_candidates(uint32_t cp, uint32_t& out_l, uint32_t& out_r) {
    if (cp == 0x0906u) { out_l = 0x0905u; out_r = 0x0905u; return true; }
    if (cp == 0x090Fu) { out_l = 0x0905u; out_r = 0x0907u; return true; }
    if (cp == 0x0913u) { out_l = 0x0905u; out_r = 0x0909u; return true; }
    if (cp == 0x0908u) { out_l = 0x0907u; out_r = 0x0907u; return true; }
    if (cp == 0x090Au) { out_l = 0x0909u; out_r = 0x0909u; return true; }
    return false;
}

// D03P24 & D03P25: Zero-copy multi-script pre-tokenizer
struct PreTokSpan { size_t offset, len; ScriptClass cls; };

inline size_t pretokenize_spans(const uint8_t* s, size_t len, PreTokSpan* out, size_t max_out) {
    if (!s || !out || len == 0 || max_out == 0) return 0;
    size_t pos = 0, n = 0;
    while (pos < len && n < max_out) {
        uint32_t cp = 0; size_t u = 0;
        if (!utf8_decode_one(s + pos, len - pos, cp, u)) { ++pos; continue; }
        ScriptClass cls = classify_script(cp);
        size_t start = pos; pos += u;
        while (pos < len) {
            uint32_t cp2 = 0; size_t u2 = 0;
            if (!utf8_decode_one(s + pos, len - pos, cp2, u2) || classify_script(cp2) != cls) break;
            pos += u2;
        }
        out[n++] = {start, pos - start, cls};
    }
    return n;
}

// D03P26, D03P27, D03P28: Hinglish normalizer & atomic C++/Python code operator tokenizer
inline size_t normalize_spaces(const uint8_t* in, size_t len, uint8_t* out, size_t max_out) {
    if (!in || !out) return 0;
    size_t w = 0; bool prev_sp = true;
    for (size_t i = 0; i < len && w < max_out; ++i) {
        bool sp = is_whitespace_cp(in[i]);
        if (sp) { if (!prev_sp) { out[w++] = ' '; prev_sp = true; } }
        else { out[w++] = ascii_lower(in[i]); prev_sp = false; }
    }
    if (w > 0 && out[w - 1] == ' ') --w;
    return w;
}

inline bool is_code_op_pair(uint8_t a, uint8_t b) {
    return (a=='='&&b=='=') || (a=='!'&&b=='=') || (a=='<'&&b=='=') || (a=='>'&&b=='=') ||
           (a=='-'&&b=='>') || (a==':'&&b==':') || (a=='&'&&b=='&') || (a=='|'&&b=='|') ||
           (a=='<'&&b=='<') || (a=='>'&&b=='>');
}

inline size_t tokenize_code_span(const uint8_t* s, size_t len, SutraToken* out, size_t max_out) {
    if (!s || !out) return 0;
    size_t n = 0;
    for (size_t i = 0; i < len && n < max_out; ++i) {
        if (i + 1 < len && is_code_op_pair(s[i], s[i + 1])) {
            uint32_t pair_id = 512u + (static_cast<uint32_t>(s[i]) << 8) + s[i + 1];
            out[n++] = SutraToken::make(ModalityTag::CODE, pair_id);
            ++i;
        } else {
            out[n++] = SutraToken::make(ModalityTag::CODE, TOK_BYTE_OFFSET + s[i]);
        }
    }
    return n;
}

// D03P29 & D03P30: On-device BPE bigram frequency finder
struct BigramResult { uint32_t left, right, count; };

inline BigramResult find_top_bigram(const uint32_t* ids, size_t n) {
    BigramResult best{0, 0, 0};
    if (!ids || n < 2) return best;
    for (size_t i = 0; i + 1 < n; ++i) {
        uint32_t l = ids[i], r = ids[i + 1], c = 0;
        for (size_t j = i; j + 1 < n; ++j) if (ids[j] == l && ids[j + 1] == r) ++c;
        if (c > best.count) best = {l, r, c};
    }
    return best;
}

} // namespace tr::d03
