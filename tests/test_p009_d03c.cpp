#include <cstdio>
#include <cstring>
#include "../domains/03_token_generation/parts/d03_tok_c2.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d03;

    Trk2Header good{{'T','R','K','2'}, 1024, 256, 0xABCDu};
    Trk2Header bad{{'X','R','K','2'}, 1024, 256, 0xABCDu};
    chk(validate_trk2_header(good) && !validate_trk2_header(bad), "01. TRK2 binary header validator rejects bad magic");

    uint32_t p1[4] = {1, 20, 30, 40}, p2[5] = {1, 20, 30, 99, 100};
    auto pm = common_prefix_len(p1, 4, p2, 5);
    chk(pm.shared_tokens == 3 && pm.reuse_ratio > 0.5f, "02. Context-Cache common prefix detects 3 reusable tokens");

    auto ws = compute_sink_window(1000, 256, 4);
    chk(ws.sink_keep == 4 && ws.tail_start == 748 && ws.tail_len == 252, "03. StreamingLLM attention-sink window keeps 4 sinks + 252 tail");

    TokenBudgetGuard bg{256, 64};
    chk(bg.can_append_prompt(100, 92) && !bg.can_append_prompt(100, 93), "04. TokenBudgetGuard protects 64-token generation reserve");

    TokenStream<8> ts; uint32_t tids[2] = {100, 101};
    chk(pack_multimodal_prompt(ts, tids, 2, 55u, true) && ts.len == 5 && ts.count_modality(ModalityTag::MEMORY) == 1 && ts.count_modality(ModalityTag::UBRL_IMG) == 1, "05. Multimodal prompt packer fuses TEXT + MEMORY + UBRL_IMG");

    uint32_t stut[6] = {5, 5, 5, 5, 9, 9};
    size_t dn = dedup_consecutive_tokens(stut, 6, 2);
    chk(dn == 4 && stut[0] == 5 && stut[1] == 5 && stut[2] == 9 && stut[3] == 9, "06. Stutter deduplicator caps repeated token runs at 2");

    uint8_t dirty[6] = {'A', 0x07u, 0x1Bu, '\n', 'B', 0x00u}, clean[6]{};
    size_t cn = sanitize_control_bytes(dirty, 6, clean, 6);
    chk(cn == 3 && clean[0] == 'A' && clean[1] == '\n' && clean[2] == 'B', "07. Adversarial: control-byte sanitizer strips ESC/BEL/NUL");

    chk(is_valid_token_range(p1, 4, 100) && !is_valid_token_range(p2, 5, 100), "08. Token range verifier catches OOB token ID 100");

    uint8_t packed[32]{}; SutraToken restored[8]{};
    size_t psz = pack_token_stream_varint(ts.buf, ts.len, packed, 32);
    size_t rcnt = unpack_token_stream_varint(packed, psz, restored, 8);
    chk(psz > 0 && rcnt == ts.len && restored[3].id() == 55u && hash_token_sequence(p1, 4) != hash_token_sequence(p2, 4), "09. Lossless varint token-stream codec & sequence hash verified");

    chk(domain03_full_lock(), "10. Domain03Lock passes 1k-op Devanagari UTF-8, BPE/varint & sink benches");

    std::printf("PHASE 009 (D03-C PARTS 41-60) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
