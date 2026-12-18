#pragma once
#include <cstdint>
#include <cstddef>

namespace tr::d04 {

// D04P01 & D04P02: DraftToken & fixed zero-malloc DraftBatch
struct DraftToken { uint32_t id; float draft_prob; float confidence; };

template <size_t K>
struct DraftBatch {
    DraftToken items[K]{};
    size_t len = 0;
    bool push(DraftToken t) { if (len >= K) return false; items[len++] = t; return true; }
    void clear() { len = 0; }
};

// D04P03, D04P04, D04P05: Lossless speculative acceptance & residual probability
struct VerifyOutcome { size_t accepted; uint32_t next_token; bool rejected; };

inline float accept_probability(float p_target, float p_draft) {
    if (p_draft <= 1e-9f) return (p_target > 0.0f) ? 1.0f : 0.0f;
    float r = p_target / p_draft;
    return (r > 1.0f) ? 1.0f : ((r < 0.0f) ? 0.0f : r);
}

inline float residual_resample_prob(float p_target, float p_draft) {
    float d = p_target - p_draft;
    return (d > 0.0f) ? d : 0.0f;
}

// D04P06 & D04P07: Deterministic greedy & lossless stochastic speculative verifiers
inline VerifyOutcome verify_draft_greedy(const DraftToken* draft, size_t n, const uint32_t* target_top1, uint32_t bonus_tok) {
    if (!draft || !target_top1) return {0, bonus_tok, true};
    for (size_t i = 0; i < n; ++i) {
        if (draft[i].id != target_top1[i]) return {i, target_top1[i], true};
    }
    return {n, bonus_tok, false};
}

inline VerifyOutcome verify_draft_stochastic(
    const DraftToken* draft, size_t n, const float* target_p_at_draft,
    const float* u_draws, const uint32_t* fallback_toks, uint32_t bonus_tok
) {
    if (!draft || !target_p_at_draft || !u_draws || !fallback_toks) return {0, bonus_tok, true};
    for (size_t i = 0; i < n; ++i) {
        if (u_draws[i] > accept_probability(target_p_at_draft[i], draft[i].draft_prob)) {
            return {i, fallback_toks[i], true};
        }
    }
    return {n, bonus_tok, false};
}

// D04P08 & D04P09: Dynamic SpecDepthController & AcceptanceTracker
struct SpecDepthController {
    uint8_t cur_k = 3, min_k = 1, max_k = 8;
    void update(size_t accepted, size_t proposed) {
        if (proposed == 0) return;
        if (accepted == proposed && cur_k < max_k) ++cur_k;
        else if (accepted * 2 < proposed && cur_k > min_k) --cur_k;
    }
};

struct AcceptanceTracker {
    uint64_t proposed = 0, accepted = 0, steps = 0;
    void record(size_t acc, size_t prop) { accepted += acc; proposed += prop; ++steps; }
    float rate() const { return proposed ? static_cast<float>(accepted) / static_cast<float>(proposed) : 0.0f; }
    float avg_tokens_per_step() const { return steps ? static_cast<float>(accepted + steps) / static_cast<float>(steps) : 1.0f; }
};

// D04P10: Exact KV-cache rewind cursor after draft rejection
inline uint32_t kv_rewind_pos(uint32_t start_pos, size_t accepted) {
    return start_pos + static_cast<uint32_t>(accepted);
}

} // namespace tr::d04
