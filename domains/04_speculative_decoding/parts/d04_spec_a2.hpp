#pragma once
#include "d04_spec_a1.hpp"

namespace tr::d04 {

// D04P11 & D04P12: Zero-neural-cost N-Gram Prompt Lookup Drafter (huge win for code & ESP32)
struct NgramDraftHit { uint32_t ids[4]{}; size_t count = 0; size_t match_pos = 0; };

inline NgramDraftHit prompt_lookup_draft(const uint32_t* hist, size_t len, size_t gram_n = 2, size_t max_k = 4) {
    NgramDraftHit hit{};
    if (!hist || gram_n == 0 || len <= gram_n) return hit;
    if (max_k > 4) max_k = 4;
    const uint32_t* needle = hist + (len - gram_n);
    for (size_t i = len - gram_n; i > 0; --i) {
        size_t pos = i - 1;
        bool eq = true;
        for (size_t j = 0; j < gram_n; ++j) if (hist[pos + j] != needle[j]) { eq = false; break; }
        if (eq && pos + gram_n < len) {
            hit.match_pos = pos;
            size_t avail = len - (pos + gram_n);
            hit.count = (avail < max_k) ? avail : max_k;
            for (size_t k = 0; k < hit.count; ++k) hit.ids[k] = hist[pos + gram_n + k];
            return hit;
        }
    }
    return hit;
}

// D04P13, D04P14, D04P15: VEGA-PIPELINE speculative hardware pre-warmer (VC-02 / prefix -> hardware)
enum class PrewarmTarget : uint8_t { NONE=0, OV2640_CAM=1, SD_SHARD_SEEK=2, SHILPA_STRIP=3, SUTRA_MATH=4, MAG_VAULT=5 };
struct VegaPrewarmRule { uint32_t trigger_tok; PrewarmTarget target; };

template <size_t N>
struct VegaPrewarmTable {
    VegaPrewarmRule rules[N]{}; size_t count = 0;
    bool add(uint32_t tok, PrewarmTarget t) { if (count >= N) return false; rules[count++] = {tok, t}; return true; }
    PrewarmTarget predict(uint32_t first_tok) const {
        for (size_t i = 0; i < count; ++i) if (rules[i].trigger_tok == first_tok) return rules[i].target;
        return PrewarmTarget::NONE;
    }
};

// D04P16, D04P17, D04P18, D04P19: Cost model, DraftSource selector & Safety guard
inline bool spec_is_profitable(float draft_ms, float verify_ms, float target_ms, uint8_t k, float alpha) {
    if (target_ms <= 0.0f || k == 0) return false;
    float spec_time = draft_ms * static_cast<float>(k) + verify_ms;
    float base_time = target_ms * (1.0f + alpha * static_cast<float>(k));
    return spec_time < base_time;
}

enum class DraftSource : uint8_t { PROMPT_NGRAM=1, PANINI_GRAMMAR=2, TINY_MODEL=3, DISABLED=4 };

inline DraftSource select_draft_source(bool is_code, bool has_grammar, float accept_rate) {
    if (accept_rate < 0.20f) return DraftSource::DISABLED;
    if (has_grammar) return DraftSource::PANINI_GRAMMAR;
    return is_code ? DraftSource::PROMPT_NGRAM : DraftSource::TINY_MODEL;
}

inline bool should_enable_spec(const AcceptanceTracker& trk, float min_rate = 0.25f) {
    return trk.steps < 4 || trk.rate() >= min_rate;
}

// D04P20: Spec-A self-test
inline bool spec_a_self_test() {
    uint32_t h[7] = {10, 20, 30, 40, 50, 10, 20};
    auto hit = prompt_lookup_draft(h, 7, 2, 3);
    return hit.count == 3 && hit.ids[0] == 30 && hit.ids[1] == 40 && hit.ids[2] == 50;
}

} // namespace tr::d04
