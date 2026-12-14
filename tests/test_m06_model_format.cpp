#include <cstdio>
#include <cstring>
#include "../include/tr_model_format.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool cond, const char* label) {
    if (cond) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", label); }
}

static bool write_mock_model(const char* path, tr::TRModelHeader h, const uint8_t* w, uint32_t wlen) {
    h.weight_bytes  = wlen;
    h.weight_crc32c = tr::crc32c(w, wlen);
    h.header_crc32c = tr::compute_trm_header_crc(h);
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    std::fwrite(&h, 1, sizeof(h), f);
    std::fwrite(w, 1, wlen, f);
    std::fclose(f);
    return true;
}

int main() {
    const char* mpath = "build/test_tiny.trm";
    uint8_t w[1024];
    for (size_t i = 0; i < sizeof(w); ++i) w[i] = static_cast<uint8_t>((i * 37u + 11u) & 0xFFu);

    tr::TRModelHeader h{};
    h.magic = tr::TRM_MAGIC; h.version = tr::TRM_VERSION;
    h.quant_type = static_cast<uint8_t>(tr::QuantType::INT8_Q8_0);
    h.group_size = 32; h.dim = 64; h.hidden_dim = 192;
    h.n_layers = 4; h.n_heads = 4; h.n_kv_heads = 2; h.vocab_size = 512; h.seq_len = 256;

    check(sizeof(tr::TRModelHeader) == 64, "01. TRModelHeader is strictly 64 bytes");
    check(write_mock_model(mpath, h, w, sizeof(w)), "02. Write valid TRM1 mock model");

    tr::StreamingModelFile mf;
    check(mf.open_and_verify(mpath), "03. StreamingModelFile verifies header + payload CRC-32C");
    check(tr::estimate_kv_cache_bytes(mf.header()) == 262144u, "04. Exact KV-cache estimate = 256 KiB");

    uint8_t slice[64] = {};
    check(mf.read_tensor(128, slice, sizeof(slice)) && std::memcmp(slice, w + 128, sizeof(slice)) == 0,
          "05. Streaming read_tensor returns exact bytes at offset 128");
    check(!mf.read_tensor(1000, slice, sizeof(slice)), "06. Adversarial: Out-of-bounds read rejected");
    mf.close();

    tr::TRModelHeader bad_gqa = h; bad_gqa.n_kv_heads = 3;
    write_mock_model("build/test_bad_gqa.trm", bad_gqa, w, sizeof(w));
    check(!mf.open_and_verify("build/test_bad_gqa.trm"), "07. Adversarial: Invalid GQA head ratio rejected");

    tr::TRModelHeader huge = h;
    huge.dim = 512; huge.n_heads = 8; huge.n_kv_heads = 8; huge.n_layers = 12; huge.seq_len = 512;
    write_mock_model("build/test_huge.trm", huge, w, sizeof(w));
    check(!mf.open_and_verify("build/test_huge.trm"), "08. Adversarial: Model exceeding 3.5 MiB PSRAM cap rejected");

    if (FILE* f = std::fopen(mpath, "r+b")) {
        std::fseek(f, 100, SEEK_SET); int ch = std::fgetc(f);
        std::fseek(f, 100, SEEK_SET); std::fputc(ch ^ 0x01, f); std::fclose(f);
    }
    check(!mf.open_and_verify(mpath), "09. Adversarial: 1-bit weight bit-rot rejected by CRC-32C");

    if (FILE* f = std::fopen("build/test_trunc.trm", "wb")) {
        h.weight_bytes = sizeof(w); h.weight_crc32c = tr::crc32c(w, sizeof(w));
        h.header_crc32c = tr::compute_trm_header_crc(h);
        std::fwrite(&h, 1, sizeof(h), f); std::fwrite(w, 1, 200, f); std::fclose(f);
    }
    check(!mf.open_and_verify("build/test_trunc.trm"), "10. Adversarial: Truncated model file rejected");

    std::printf("MILESTONE 06 (MODEL FORMAT) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
