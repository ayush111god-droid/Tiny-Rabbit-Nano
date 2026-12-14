#include <cstdio>
#include <cstring>
#include "tr_lz4.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool c, const char* msg) {
    if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", msg); }
}

int main() {
    uint8_t cbuf[1024], dbuf[1024];

    // 1. Repetitive text compresses well & round-trips losslessly
    const char* rep = "Tiny Rabbit Nano CHAKRA-FS v3 slab record! "
                      "Tiny Rabbit Nano CHAKRA-FS v3 slab record! "
                      "Tiny Rabbit Nano CHAKRA-FS v3 slab record! ";
    size_t rlen = std::strlen(rep);
    size_t clen = tr::TinyLZ4::compress(reinterpret_cast<const uint8_t*>(rep), rlen, cbuf, sizeof(cbuf));
    size_t dlen = tr::TinyLZ4::decompress(cbuf, clen, dbuf, sizeof(dbuf));
    check(clen > 0 && clen < rlen, "01. Repetitive text compresses smaller");
    check(dlen == rlen && std::memcmp(rep, dbuf, rlen) == 0, "02. Repetitive round-trip lossless");

    // 2. Tiny 1-byte input
    uint8_t one = 0x42;
    size_t c1 = tr::TinyLZ4::compress(&one, 1, cbuf, sizeof(cbuf));
    size_t d1 = tr::TinyLZ4::decompress(cbuf, c1, dbuf, sizeof(dbuf));
    check(d1 == 1 && dbuf[0] == 0x42, "03. 1-byte input round-trip");

    // 3. Incompressible high-entropy bytes
    uint8_t rand_in[256];
    uint32_t s = 0x12345678u;
    for (int i = 0; i < 256; ++i) { s = s * 1664525u + 1013904223u; rand_in[i] = static_cast<uint8_t>(s >> 24); }
    size_t cr = tr::TinyLZ4::compress(rand_in, sizeof(rand_in), cbuf, sizeof(cbuf));
    size_t dr = tr::TinyLZ4::decompress(cbuf, cr, dbuf, sizeof(dbuf));
    check(dr == sizeof(rand_in) && std::memcmp(rand_in, dbuf, sizeof(rand_in)) == 0, "04. Incompressible bytes round-trip");

    // 4. Adversarial negative / boundary checks (STRICT UEIP)
    check(tr::TinyLZ4::compress(rand_in, 0, cbuf, sizeof(cbuf)) == 0, "05. Reject empty input");
    check(tr::TinyLZ4::compress(rand_in, 256, cbuf, 10) == 0, "06. Reject tiny compress dst_cap");
    check(tr::TinyLZ4::decompress(cbuf, 3, dbuf, sizeof(dbuf)) == 0, "07. Reject truncated header");
    check(tr::TinyLZ4::decompress(cbuf, cr, dbuf, 16) == 0, "08. Reject tiny decompress dst_cap");
    // Corrupt offset to 0 (invalid)
    uint8_t bad[10] = {10, 0, 0, 0, 0x10, 'A', 0, 0, 0, 0};
    check(tr::TinyLZ4::decompress(bad, sizeof(bad), dbuf, sizeof(dbuf)) == 0, "09. Reject zero match offset");

    std::printf("SLICE 2A (LZ4) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
