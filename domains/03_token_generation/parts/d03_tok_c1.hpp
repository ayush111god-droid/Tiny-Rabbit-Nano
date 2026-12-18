#pragma once
#include "d03_tok_b2.hpp"
#include "../../01_core_architecture/parts/d01_core_a.hpp"

namespace tr::d03 {

// D03P41 & D03P42: TRK2 compact binary vocabulary header & validator
struct Trk2Header {
    uint8_t  magic[4]; // 'T','R','K','2'
    uint32_t vocab_size;
    uint32_t merge_count;
    uint32_t checksum;
};

inline bool validate_trk2_header(const Trk2Header& h) {
    return h.magic[0]=='T' && h.magic[1]=='R' && h.magic[2]=='K' && h.magic[3]=='2' &&
           h.vocab_size >= 256u && h.merge_count <= h.vocab_size && h.checksum != 0u;
}

// D03P43 & D03P44: Context-Cache common prefix matcher
struct PrefixMatchResult { size_t shared_tokens; float reuse_ratio; };

inline PrefixMatchResult common_prefix_len(const uint32_t* a, size_t na, const uint32_t* b, size_t nb) {
    if (!a || !b || na == 0 || nb == 0) return {0, 0.0f};
    size_t lim = (na < nb) ? na : nb, k = 0;
    while (k < lim && a[k] == b[k]) ++k;
    return {k, static_cast<float>(k) / static_cast<float>(nb)};
}

// D03P45 & D03P46: StreamingLLM attention-sink + sliding tail window
struct WindowSlice { size_t sink_keep; size_t tail_start; size_t tail_len; };

inline WindowSlice compute_sink_window(size_t total, size_t max_ctx, size_t sink_n = 4) {
    if (total <= max_ctx) return {total, total, 0};
    size_t sk = (sink_n < max_ctx) ? sink_n : max_ctx;
    size_t tl = max_ctx - sk;
    return {sk, total - tl, tl};
}

// D03P47: Prompt vs generation token reserve guard
struct TokenBudgetGuard {
    size_t max_ctx = 256, reserve_gen = 64;
    bool can_append_prompt(size_t cur_len, size_t add_n) const {
        return max_ctx > reserve_gen && (cur_len + add_n) <= (max_ctx - reserve_gen);
    }
};

// D03P48: Multi-modal prompt packer (BOS + text + optional memory cite + UBRL marker)
template <size_t N>
inline bool pack_multimodal_prompt(TokenStream<N>& out, const uint32_t* text_ids, size_t n_text, uint32_t mem_id, bool with_ubrl) {
    out.clear();
    if (!out.push(SutraToken::make(ModalityTag::TEXT, TOK_BOS))) return false;
    for (size_t i = 0; i < n_text; ++i)
        if (!out.push(SutraToken::make(ModalityTag::TEXT, text_ids[i]))) return false;
    if (mem_id > 0 && !out.push(encode_mem_citation(mem_id))) return false;
    if (with_ubrl && !out.push(SutraToken::make(ModalityTag::UBRL_IMG, TOK_UBRL_START))) return false;
    return true;
}

// D03P49 & D03P50: Token-sequence hash & stutter deduplicator
inline uint64_t hash_token_sequence(const uint32_t* ids, size_t n) {
    return (ids && n > 0) ? tr::d01::fnv1a_64(ids, n * sizeof(uint32_t)) : 0ULL;
}

inline size_t dedup_consecutive_tokens(uint32_t* ids, size_t n, size_t max_rep = 2) {
    if (!ids || n == 0 || max_rep == 0) return 0;
    size_t w = 1, rep = 1;
    for (size_t i = 1; i < n; ++i) {
        if (ids[i] == ids[w - 1]) { if (rep < max_rep) { ids[w++] = ids[i]; ++rep; } }
        else { ids[w++] = ids[i]; rep = 1; }
    }
    return w;
}

} // namespace tr::d03
