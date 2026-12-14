#include <cstdio>
#include <cstring>
#include "../include/tr_tokenizer.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool cond, const char* label) {
    if (cond) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", label); }
}

int main() {
    tr::ByteBPETokenizer tok;
    uint16_t ids[128] = {};
    char out[128] = {};

    const char* hi = "नमस्ते bhai! 12+8=20";
    size_t n = tok.encode(hi, ids, 128, true, true);
    check(n > 4 && ids[0] == tr::TOK_BOS && ids[n - 1] == tr::TOK_EOS,
          "01. Encodes UTF-8 Hindi+Hinglish with BOS/EOS");
    tok.decode(ids, n, out, sizeof(out));
    check(std::strcmp(out, hi) == 0, "02. UTF-8 Hindi+Hinglish decodes losslessly");

    uint16_t t_es   = tok.add_merge(tr::TOK_BYTE_BASE + 'e', tr::TOK_BYTE_BASE + 's', 100);
    uint16_t t_esp  = tok.add_merge(t_es, tr::TOK_BYTE_BASE + 'p', 90);
    uint16_t t_esp3 = tok.add_merge(t_esp, tr::TOK_BYTE_BASE + '3', 80);
    uint16_t t_e32  = tok.add_merge(t_esp3, tr::TOK_BYTE_BASE + '2', 70);
    check(t_e32 == tr::TOK_MERGE_BASE + 3, "03. Multi-step BPE merges registered cleanly");

    size_t n_comp = tok.encode("esp32 esp32", ids, 128);
    check(n_comp == 3 && ids[0] == t_e32 && ids[2] == t_e32,
          "04. BPE compresses 11-byte 'esp32 esp32' down to 3 tokens");
    tok.decode(ids, n_comp, out, sizeof(out));
    check(std::strcmp(out, "esp32 esp32") == 0, "05. Merged BPE tokens decode back verbatim");

    const char* kpath = "build/test_tok.trk";
    check(tok.save_bin(kpath), "06. Save tokenizer TRK1 binary with CRC-32C");
    tr::ByteBPETokenizer tok2;
    check(tok2.load_bin(kpath) && tok2.vocab_size() == tok.vocab_size(),
          "07. Reload tokenizer TRK1 binary cleanly");
    size_t n2 = tok2.encode("esp32", ids, 128);
    check(n2 == 1 && ids[0] == t_e32, "08. Reloaded tokenizer produces identical BPE merge ID");

    if (FILE* f = std::fopen(kpath, "r+b")) {
        std::fseek(f, 12, SEEK_SET); int ch = std::fgetc(f);
        std::fseek(f, 12, SEEK_SET); std::fputc(ch ^ 0x01, f); std::fclose(f);
    }
    check(!tok2.load_bin(kpath), "09. Adversarial: 1-bit corrupted TRK1 file rejected by CRC-32C");

    char tiny[4] = {};
    tok.decode(ids, 1, tiny, sizeof(tiny));
    check(tiny[3] == '\0' && tok.encode("", ids, 128) == 0,
          "10. Adversarial: Tiny decode buffer & empty input handled safely");

    std::printf("MILESTONE 07 (TOKENIZER) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
