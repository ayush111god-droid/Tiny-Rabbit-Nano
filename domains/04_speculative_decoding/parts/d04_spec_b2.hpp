#pragma once
#include "d04_spec_b1.hpp"

namespace tr::d04 {

// D04P31 & D04P32: Experiential LearnedDraftCache (learns user's frequent token pairs live)
struct SuffixRule { uint32_t prev_tok, next_tok, hits; };

template <size_t N>
struct LearnedDraftCache {
    SuffixRule rules[N]{}; size_t count = 0;
    void record(uint32_t prev, uint32_t next) {
        for (size_t i = 0; i < count; ++i)
            if (rules[i].prev_tok == prev && rules[i].next_tok == next) { ++rules[i].hits; return; }
        if (count < N) rules[count++] = {prev, next, 1};
    }
    bool predict(uint32_t prev, uint32_t& out_next, uint32_t min_hits = 2) const {
        uint32_t best_h = 0, best_tok = 0;
        for (size_t i = 0; i < count; ++i) {
            if (rules[i].prev_tok == prev && rules[i].hits >= min_hits && rules[i].hits > best_h) {
                best_h = rules[i].hits; best_tok = rules[i].next_tok;
            }
        }
        if (best_h == 0) return false;
        out_next = best_tok; return true;
    }
};

// D04P33 & D04P34: Hybrid zero-FLOP drafter (Panini -> Prompt N-gram -> Experiential Cache)
struct HybridDraftProposal { DraftSource src; uint32_t ids[4]{}; size_t count = 0; };

template <size_t MAX_EDGES, size_t CACHE_N>
inline HybridDraftProposal propose_hybrid_draft(
    const tr::d01::PaniniFsm<MAX_EDGES>& fsm, const uint32_t* hist, size_t hlen,
    const LearnedDraftCache<CACHE_N>& cache, size_t max_k = 4
) {
    HybridDraftProposal prop{DraftSource::DISABLED, {}, 0};
    if (max_k > 4) max_k = 4;
    size_t pf = panini_forced_draft(fsm, prop.ids, max_k);
    if (pf > 0) { prop.src = DraftSource::PANINI_GRAMMAR; prop.count = pf; return prop; }
    auto ng = prompt_lookup_draft(hist, hlen, 2, max_k);
    if (ng.count > 0) {
        prop.src = DraftSource::PROMPT_NGRAM; prop.count = ng.count;
        for (size_t i = 0; i < ng.count; ++i) prop.ids[i] = ng.ids[i];
        return prop;
    }
    uint32_t nxt = 0;
    if (hist && hlen > 0 && cache.predict(hist[hlen - 1], nxt)) {
        prop.src = DraftSource::TINY_MODEL; prop.ids[0] = nxt; prop.count = 1;
    }
    return prop;
}

// D04P35, D04P36, D04P37, D04P38, D04P39: Latency budget, Batch plan, Rejection histogram & Commit
struct VerifyLatencyBudget { float max_verify_ms = 25.0f; bool ok(float actual_ms) const { return actual_ms <= max_verify_ms; } };

inline uint8_t optimal_verify_batch(size_t free_ram_bytes, size_t bytes_per_tok, uint8_t max_k = 8) {
    if (bytes_per_tok == 0) return 1;
    size_t fit = free_ram_bytes / bytes_per_tok;
    if (fit == 0) return 1;
    return (fit > max_k) ? max_k : static_cast<uint8_t>(fit);
}

struct DraftRejectStats {
    uint32_t rej_at[8]{};
    void record_rejection(size_t pos) { if (pos < 8) ++rej_at[pos]; }
    uint8_t recommended_k(uint32_t threshold = 5) const {
        for (uint8_t i = 0; i < 8; ++i) if (rej_at[i] >= threshold) return (i == 0) ? 1u : i;
        return 4u;
    }
};

inline size_t commit_verified_tokens(uint32_t* dst, size_t dst_len, size_t dst_cap, const DraftToken* draft, const VerifyOutcome& v) {
    if (!dst || !draft) return dst_len;
    for (size_t i = 0; i < v.accepted && dst_len < dst_cap; ++i) dst[dst_len++] = draft[i].id;
    if (dst_len < dst_cap) dst[dst_len++] = v.next_token;
    return dst_len;
}

// D04P40: Spec-B self-test
inline bool spec_b_self_test() {
    tr::d01::PaniniFsm<2> fsm; fsm.add_edge(0, {5, 5}, 1); fsm.add_edge(1, {9, 9}, 2);
    uint32_t out[4]{};
    return panini_forced_draft(fsm, out, 4) == 2 && out[0] == 5 && out[1] == 9;
}

} // namespace tr::d04
