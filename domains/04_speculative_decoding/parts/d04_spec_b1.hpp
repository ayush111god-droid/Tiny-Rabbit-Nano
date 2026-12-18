#pragma once
#include "d04_spec_a2.hpp"
#include "../../01_core_architecture/parts/d01_core_b.hpp"

namespace tr::d04 {

// D04P21, D04P22, D04P23, D04P24: Speculative Candidate Tree, Causal Mask & Longest Accepted Path
struct SpecTreeNode { uint32_t token_id; int16_t parent; uint8_t depth; float score; };

template <size_t N>
struct SpecCandidateTree {
    SpecTreeNode nodes[N]{}; size_t count = 0;
    void clear() { count = 0; }
    int16_t add_root(uint32_t tok, float sc = 1.0f) {
        if (count >= N) return -1;
        int16_t idx = static_cast<int16_t>(count);
        nodes[count++] = {tok, -1, 0, sc};
        return idx;
    }
    int16_t add_child(int16_t parent, uint32_t tok, float sc = 1.0f) {
        if (count >= N || parent < 0 || static_cast<size_t>(parent) >= count) return -1;
        int16_t idx = static_cast<int16_t>(count);
        nodes[count++] = {tok, parent, static_cast<uint8_t>(nodes[parent].depth + 1u), sc};
        return idx;
    }
    uint32_t causal_mask(size_t idx) const {
        if (idx >= count || idx >= 32) return 0u;
        uint32_t mask = 0u;
        int16_t cur = static_cast<int16_t>(idx);
        while (cur >= 0 && cur < 32) { mask |= (1u << cur); cur = nodes[cur].parent; }
        return mask;
    }
};

template <size_t N>
inline size_t verify_tree_longest_path(const SpecCandidateTree<N>& tree, const uint32_t* target_top1, uint32_t* out, size_t max_out) {
    if (!target_top1 || !out || tree.count == 0) return 0;
    int16_t best_leaf = -1; uint8_t best_depth = 0;
    for (size_t i = 0; i < tree.count; ++i) {
        bool ok = true; int16_t cur = static_cast<int16_t>(i);
        while (cur >= 0) {
            if (tree.nodes[cur].token_id != target_top1[cur]) { ok = false; break; }
            cur = tree.nodes[cur].parent;
        }
        if (ok && (best_leaf < 0 || tree.nodes[i].depth > best_depth)) {
            best_leaf = static_cast<int16_t>(i); best_depth = tree.nodes[i].depth;
        }
    }
    if (best_leaf < 0) return 0;
    size_t len = static_cast<size_t>(best_depth) + 1u;
    if (len > max_out) len = max_out;
    int16_t cur = best_leaf;
    for (size_t k = len; k > 0 && cur >= 0; --k) { out[k - 1] = tree.nodes[cur].token_id; cur = tree.nodes[cur].parent; }
    return len;
}

// D04P25 & D04P26: Medusa parallel multi-head verification
struct MedusaHeadDraft { uint32_t heads[4]{}; size_t n = 0; };
inline size_t verify_medusa_heads(const MedusaHeadDraft& d, const uint32_t* target_top1) {
    if (!target_top1) return 0;
    size_t acc = 0;
    while (acc < d.n && acc < 4 && d.heads[acc] == target_top1[acc]) ++acc;
    return acc;
}

// D04P27 & D04P28: Zero-FLOP Panini-Backus forced-token drafting
template <size_t MAX_EDGES>
inline uint8_t count_legal_fsm_symbols(const tr::d01::PaniniFsm<MAX_EDGES>& fsm, uint8_t& single_out) {
    uint8_t cnt = 0;
    for (uint8_t s = 0; s < 64; ++s) {
        if (fsm.is_allowed(s)) { single_out = s; ++cnt; }
    }
    return cnt;
}

template <size_t MAX_EDGES>
inline size_t panini_forced_draft(tr::d01::PaniniFsm<MAX_EDGES> fsm_copy, uint32_t* out, size_t max_k) {
    if (!out) return 0;
    size_t n = 0;
    while (n < max_k) {
        uint8_t sym = 0;
        if (count_legal_fsm_symbols(fsm_copy, sym) != 1u) break;
        if (!fsm_copy.step(sym)) break;
        out[n++] = sym;
    }
    return n;
}

// D04P29 & D04P30: Draft entropy gate & confidence pruner
inline bool draft_entropy_ok(float draft_entropy, float max_h = 1.5f) { return draft_entropy <= max_h; }

template <size_t K>
inline size_t prune_low_conf_draft(DraftBatch<K>& b, float min_conf = 0.35f) {
    for (size_t i = 0; i < b.len; ++i) {
        if (b.items[i].confidence < min_conf) { b.len = i; return i; }
    }
    return b.len;
}

} // namespace tr::d04
