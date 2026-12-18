#include <cstdio>
#include "../domains/03_token_generation/parts/d03_tok_a2.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d03;

    auto t = SutraToken::make(ModalityTag::UBRL_IMG, 12345u, 7u);
    chk(t.modality() == ModalityTag::UBRL_IMG && t.id() == 12345u && t.flags() == 7u, "01. SutraToken packs modality, flags & 24-bit ID");

    chk(tok_a_self_test(), "02. Devanagari UTF-8 encode/decode round-trips 'क' (U+0915)");

    uint8_t bad_utf8[2] = {0xC0u, 0xAFu}; uint32_t cp = 0; size_t u = 0;
    chk(!utf8_decode_one(bad_utf8, 2, cp, u), "03. Adversarial: overlong UTF-8 sequence rejected");

    chk(is_devanagari_vowel_or_matra(0x093Eu) && !is_devanagari_vowel_or_matra(0x0915u), "04. Devanagari matra vs consonant classified");
    chk(classify_script('A') == ScriptClass::ASCII_LETTER && classify_script('7') == ScriptClass::DIGIT && classify_script(0x0915u) == ScriptClass::DEVANAGARI, "05. Multi-script classifier accurate");

    BpeVocabTable<4> vocab;
    vocab.add_merge(TOK_BYTE_OFFSET + 'a', TOK_BYTE_OFFSET + 'b', 300u);
    vocab.add_merge(300u, TOK_BYTE_OFFSET + 'c', 301u);
    const uint8_t txt[4] = {'a','b','c','d'}; uint32_t ids[4]{};
    size_t n = byte_encode(txt, 4, ids, 4);
    n = apply_bpe_merges(ids, n, vocab);
    chk(n == 2 && ids[0] == 301u && ids[1] == TOK_BYTE_OFFSET + 'd', "06. Zero-malloc BPE merges 'abcd' -> [301, 'd']");

    uint8_t b = 0;
    chk(byte_decode_id(TOK_BYTE_OFFSET + 'Z', b) && b == 'Z' && !byte_decode_id(301u, b), "07. Base byte decode rejects merged/special IDs");

    TokenStream<2> ts;
    chk(ts.push(SutraToken::make(ModalityTag::TEXT, 1)) && ts.push(SutraToken::make(ModalityTag::UBRL_IMG, 2)) && !ts.push(SutraToken::make(ModalityTag::AUDIO, 3)) && ts.truncated && ts.count_modality(ModalityTag::UBRL_IMG) == 1, "08. TokenStream enforces bound & counts modalities");

    uint8_t vbuf[5]{}; uint8_t vn = pack_varint_u32(300000u, vbuf); uint32_t vout = 0; size_t vused = 0;
    chk(vn == 3 && unpack_varint_u32(vbuf, vn, vout, vused) && vout == 300000u && vused == 3, "09. Compact varint packs 300,000 in 3 bytes & unpacks exact");

    uint8_t trunc_v[1] = {0x80u};
    chk(!unpack_varint_u32(trunc_v, 1, vout, vused), "10. Adversarial: truncated varint cleanly rejected");

    std::printf("PHASE 007 (D03-A PARTS 01-20) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
