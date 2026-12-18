#include <cstdio>
#include "../domains/04_speculative_decoding/parts/d04_spec_b2.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d01;
    using namespace tr::d04;

    SpecCandidateTree<8> tree;
    int16_t r = tree.add_root(10);
    int16_t c1 = tree.add_child(r, 20);
    int16_t c2 = tree.add_child(r, 99);
    int16_t g1 = tree.add_child(c1, 30);
    chk(tree.causal_mask(g1) == ((1u<<r)|(1u<<c1)|(1u<<g1)) && (tree.causal_mask(g1) & (1u<<c2)) == 0, "01. Tree causal mask isolates exact ancestor chain");

    uint32_t target[4] = {10, 20, 88, 30}; uint32_t path[4]{};
    size_t plen = verify_tree_longest_path(tree, target, path, 4);
    chk(plen == 3 && path[0] == 10 && path[1] == 20 && path[2] == 30, "02. Tree verifier selects longest valid branch [10,20,30]");

    MedusaHeadDraft md{{11, 22, 33, 44}, 4}; uint32_t mt[4] = {11, 22, 99, 44};
    chk(verify_medusa_heads(md, mt) == 2, "03. Medusa parallel head verifier accepts exact 2-head prefix");

    chk(spec_b_self_test(), "04. Zero-FLOP Panini-Backus forced drafter emits deterministic syntax tokens");

    DraftBatch<4> db; db.push({1, 0.9f, 0.9f}); db.push({2, 0.8f, 0.2f}); db.push({3, 0.7f, 0.9f});
    chk(prune_low_conf_draft(db, 0.35f) == 1 && db.len == 1, "05. Confidence pruner trims low-confidence tail cleanly");

    LearnedDraftCache<8> cache;
    cache.record(100, 200); cache.record(100, 200); cache.record(100, 201);
    uint32_t pred = 0;
    chk(cache.predict(100, pred) && pred == 200, "06. Experiential LearnedDraftCache predicts highest-frequency continuation");

    PaniniFsm<2> empty_fsm;
    uint32_t hist[2] = {50, 100};
    auto hyb = propose_hybrid_draft(empty_fsm, hist, 2, cache, 4);
    chk(hyb.count == 1 && hyb.ids[0] == 200, "07. Hybrid drafter falls through to experiential cache seamlessly");

    VerifyLatencyBudget lb{25.0f};
    chk(lb.ok(18.0f) && !lb.ok(30.0f) && optimal_verify_batch(4096, 1024, 8) == 4, "08. Latency budget & RAM batch planner enforced");

    DraftRejectStats rs; for (int i = 0; i < 6; ++i) rs.record_rejection(2);
    chk(rs.recommended_k(5) == 2, "09. Per-position rejection histogram tunes optimal depth k=2");

    uint32_t out_seq[8] = {1}; VerifyOutcome vo{1, 99, true};
    size_t nlen = commit_verified_tokens(out_seq, 1, 8, db.items, vo);
    chk(nlen == 3 && out_seq[1] == 1 && out_seq[2] == 99 && draft_entropy_ok(0.8f), "10. Atomic token commit appends accepted + correction token");

    std::printf("PHASE 011 (D04-B PARTS 21-40) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
