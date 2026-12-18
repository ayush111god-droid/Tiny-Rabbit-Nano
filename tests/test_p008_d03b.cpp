#include <cstdio>
#include <cstring>
#include "../domains/03_token_generation/parts/d03_tok_b2.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d03;

    chk(tok_b_self_test() && apply_sandhi_join(0x0905u, 0x0909u) == 0x0913u, "01. Panini Guna & Savarna-Dirgha Sandhi join/split exact");

    const char* mix = "Hi 42 \xE0\xA4\x95\xE0\xA4\x96"; // "Hi 42 कख"
    PreTokSpan sp[8]{};
    size_t ns = pretokenize_spans(reinterpret_cast<const uint8_t*>(mix), std::strlen(mix), sp, 8);
    chk(ns == 5 && sp[0].cls == ScriptClass::ASCII_LETTER && sp[2].cls == ScriptClass::DIGIT && sp[4].cls == ScriptClass::DEVANAGARI, "02. Multi-script pretokenizer separates ASCII, digits & Devanagari");

    uint8_t norm[32]{}; const char* raw = "  Hello   WORLD  ";
    size_t nl = normalize_spaces(reinterpret_cast<const uint8_t*>(raw), std::strlen(raw), norm, 32);
    chk(nl == 11 && std::memcmp(norm, "hello world", 11) == 0, "03. Hinglish/ASCII space normalizer trims & collapses");

    SutraToken ct[8]{}; const char* code = "a==b->c";
    size_t nc = tokenize_code_span(reinterpret_cast<const uint8_t*>(code), 7, ct, 8);
    chk(nc == 5 && ct[1].id() > 512u && ct[3].id() > 512u, "04. Code tokenizer fuses '==' and '->' into atomic tokens");

    uint32_t seq[6] = {10, 20, 30, 10, 20, 40};
    auto bg = find_top_bigram(seq, 6);
    chk(bg.left == 10 && bg.right == 20 && bg.count == 2, "05. On-device BPE bigram finder locates top pair");

    StreamDetokenizer<16> sd;
    chk(sd.feed_byte(0xE0u) && sd.olen == 0 && sd.feed_byte(0xA4u) && sd.olen == 0 && sd.feed_byte(0x95u) && sd.olen == 3, "06. StreamDetokenizer buffers partial 3-byte Devanagari cleanly");

    JsonTokenGuard jg; const char* js = "{\"ok\":[1,2]}";
    bool jok = true; for (size_t i = 0; js[i]; ++i) jok = jok && jg.feed(static_cast<uint8_t>(js[i]));
    chk(jok && jg.balanced() && !jg.feed('}'), "07. JsonTokenGuard verifies balance & rejects extra closing brace");

    UbrlFrameGuard ug;
    ug.feed(SutraToken::make(ModalityTag::UBRL_IMG, TOK_UBRL_START));
    for (uint32_t l = 0; l < 4; ++l) ug.feed(SutraToken::make(ModalityTag::UBRL_IMG, l));
    chk(ug.has_draft_4() && !ug.has_all_9(), "08. UbrlFrameGuard tracks 4-layer DRAFT vs 9-layer ULTRA");

    StopSequenceMatcher<2> sm; uint32_t pat[2] = {9, 99}; sm.set_pattern(pat);
    chk(!sm.feed(1) && !sm.feed(9) && sm.feed(99), "09. Rolling stop-sequence matcher fires on exact sequence");

    float lg[8] = {1,1,1,1,1,1,1,1}; suppress_special_tokens(lg, 8, true);
    auto mc = encode_mem_citation(777u);
    chk(lg[TOK_PAD] < -1e20f && lg[TOK_EOS] == 1.0f && is_valid_mem_citation(mc) && bytes_per_token(100, 25) == 4.0f, "10. Special suppression, memory citation & compression ratio verified");

    std::printf("PHASE 008 (D03-B PARTS 21-40) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
