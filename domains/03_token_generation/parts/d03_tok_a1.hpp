#pragma once
#include <cstdint>
#include <cstddef>

namespace tr::d03 {

// D03P01 & D03P02: Unified SUTRA-IR multi-modality token (32-bit packed)
enum class ModalityTag : uint8_t { TEXT=0, CODE=1, MATH=2, UBRL_IMG=3, UBRL_3D=4, AUDIO=5, TOOL=6, MEMORY=7 };

struct SutraToken {
    uint32_t raw = 0;
    static SutraToken make(ModalityTag m, uint32_t id, uint8_t flags = 0) {
        uint32_t v = (static_cast<uint32_t>(static_cast<uint8_t>(m) & 7u) << 29) |
                     (static_cast<uint32_t>(flags & 0x1Fu) << 24) | (id & 0x00FFFFFFu);
        return {v};
    }
    ModalityTag modality() const { return static_cast<ModalityTag>((raw >> 29) & 7u); }
    uint8_t flags() const { return static_cast<uint8_t>((raw >> 24) & 0x1Fu); }
    uint32_t id() const { return raw & 0x00FFFFFFu; }
};

// D03P03: Reserved Special Tokens
enum SpecialId : uint32_t {
    TOK_PAD = 0, TOK_BOS = 1, TOK_EOS = 2, TOK_UNK = 3,
    TOK_TOOL_START = 4, TOK_TOOL_END = 5, TOK_MEM_CITE = 6, TOK_UBRL_START = 7,
    TOK_BYTE_OFFSET = 16
};

// D03P04, D03P05, D03P06: Safe RFC-3629 UTF-8 decode & encode
inline uint8_t utf8_seq_len(uint8_t lead) {
    if (lead < 0x80u) return 1;
    if ((lead & 0xE0u) == 0xC0u) return 2;
    if ((lead & 0xF0u) == 0xE0u) return 3;
    if ((lead & 0xF8u) == 0xF0u) return 4;
    return 0;
}

inline bool utf8_decode_one(const uint8_t* s, size_t len, uint32_t& cp, size_t& used) {
    if (!s || len == 0) return false;
    uint8_t n = utf8_seq_len(s[0]);
    if (n == 0 || n > len) return false;
    if (n == 1) { cp = s[0]; used = 1; return true; }
    uint32_t v = (n == 2) ? (s[0] & 0x1Fu) : ((n == 3) ? (s[0] & 0x0Fu) : (s[0] & 0x07u));
    for (uint8_t i = 1; i < n; ++i) {
        if ((s[i] & 0xC0u) != 0x80u) return false;
        v = (v << 6) | (s[i] & 0x3Fu);
    }
    if ((n == 2 && v < 0x80u) || (n == 3 && v < 0x800u) || (n == 4 && (v < 0x10000u || v > 0x10FFFFu))) return false;
    cp = v; used = n; return true;
}

inline uint8_t utf8_encode_one(uint32_t cp, uint8_t out[4]) {
    if (cp < 0x80u) { out[0] = static_cast<uint8_t>(cp); return 1; }
    if (cp < 0x800u) { out[0] = 0xC0u | (cp >> 6); out[1] = 0x80u | (cp & 0x3Fu); return 2; }
    if (cp < 0x10000u) { out[0] = 0xE0u | (cp >> 12); out[1] = 0x80u | ((cp >> 6) & 0x3Fu); out[2] = 0x80u | (cp & 0x3Fu); return 3; }
    if (cp <= 0x10FFFFu) { out[0] = 0xF0u | (cp >> 18); out[1] = 0x80u | ((cp >> 12) & 0x3Fu); out[2] = 0x80u | ((cp >> 6) & 0x3Fu); out[3] = 0x80u | (cp & 0x3Fu); return 4; }
    return 0;
}

// D03P07, D03P08, D03P09, D03P10: Devanagari & script classifiers
inline bool is_devanagari(uint32_t cp) { return cp >= 0x0900u && cp <= 0x097Fu; }
inline bool is_devanagari_vowel_or_matra(uint32_t cp) {
    return (cp >= 0x0904u && cp <= 0x0914u) || (cp >= 0x093Eu && cp <= 0x094Du);
}
inline uint8_t ascii_lower(uint8_t c) { return (c >= 'A' && c <= 'Z') ? static_cast<uint8_t>(c + 32) : c; }
inline bool is_whitespace_cp(uint32_t cp) { return cp == ' ' || cp == '\t' || cp == '\n' || cp == '\r'; }

enum class ScriptClass : uint8_t { ASCII_LETTER=1, DEVANAGARI=2, DIGIT=3, PUNCT=4, WHITESPACE=5, OTHER=6 };
inline ScriptClass classify_script(uint32_t cp) {
    if (is_whitespace_cp(cp)) return ScriptClass::WHITESPACE;
    if (is_devanagari(cp)) return ScriptClass::DEVANAGARI;
    if (cp >= '0' && cp <= '9') return ScriptClass::DIGIT;
    if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z')) return ScriptClass::ASCII_LETTER;
    if (cp >= 33 && cp <= 126) return ScriptClass::PUNCT;
    return ScriptClass::OTHER;
}

} // namespace tr::d03
