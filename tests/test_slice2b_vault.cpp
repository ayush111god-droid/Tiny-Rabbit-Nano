#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "tr_slab_vault.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool c, const char* msg) {
    if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", msg); }
}

int main() {
    const char* root = "build/tr_vault_test";
    tr::SlabVault v;
    check(v.mount(root) && v.active_epoch() == 1, "01. Mount Python-initialized CHAKRA-FS superblock");

    // 2. Semantic put + search
    check(v.put("vc02 baud", "115200 8N1 on UART2 GPIO16/17"), "02. Put semantic fact");
    auto r1 = v.search("vc02 baud");
    check(r1.found && std::strstr(r1.value, "115200") != nullptr, "03. Search retrieves semantic fact");

    // 3. Deduplication does not grow write_offset
    uint32_t off_before = v.write_offset();
    v.put("vc02 baud", "115200 8N1 on UART2 GPIO16/17");
    check(v.write_offset() == off_before, "04. Exact duplicate deduplicated");

    // 4. MAG encrypted write + plaintext-not-on-disk proof + wrong-PIN rejection
    v.set_mag_pin("akm_pin_2026");
    check(v.put("secret diary", "SECRET_TOKEN_9944", tr::MemoryPlane::MAG), "05. Put MAG encrypted record");
    auto r_mag = v.search("secret diary");
    check(r_mag.found && std::strcmp(r_mag.value, "SECRET_TOKEN_9944") == 0, "06. Correct PIN decrypts MAG");

    // Verify plaintext is absent from slab_00.bin on disk
    bool leaked = false;
    if (FILE* f = std::fopen("build/tr_vault_test/vault/smriti/slab_00.bin", "rb")) {
        char buf[4096] = {};
        size_t n = std::fread(buf, 1, sizeof(buf) - 1, f);
        std::fclose(f);
        for (size_t i = 0; i + 12 < n; ++i) {
            if (std::memcmp(buf + i, "SECRET_TOKEN", 12) == 0) leaked = true;
        }
    }
    check(!leaked, "07. Adversarial: MAG plaintext NOT present on disk");

    tr::SlabVault wrong_v;
    wrong_v.set_mag_pin("wrong_pin_0000");
    wrong_v.mount(root);
    check(!wrong_v.search("secret diary").found, "08. Adversarial: Wrong PIN cannot read MAG record");

    // 5. TRUTH-DIFF + KALACHAKRA Rollback
    v.begin_epoch(); // Epoch 2
    bool conflict = false;
    char old_val[128] = {};
    v.put("vc02 baud", "9600 wrong rate", tr::MemoryPlane::SEMANTIC, 1, &conflict, old_val, sizeof(old_val));
    check(conflict && std::strstr(old_val, "115200") != nullptr, "09. TRUTH-DIFF detects conflict & returns old value");
    check(std::strstr(v.search("vc02 baud").value, "9600") != nullptr, "10. Epoch 2 returns newest value");
    check(v.rollback_epoch() && std::strstr(v.search("vc02 baud").value, "115200") != nullptr, "11. KALACHAKRA rollback restores Epoch 1");

    // 6. Adversarial: Shred superblock_a.bin -> failover to superblock_b.bin
    if (FILE* f = std::fopen("build/tr_vault_test/vault/boot_index/superblock_a.bin", "wb")) {
        uint8_t junk[32]; std::memset(junk, 0xFF, 32);
        std::fwrite(junk, 1, 32, f); std::fclose(f);
    }
    tr::SlabVault recovered;
    recovered.set_mag_pin("akm_pin_2026");
    recovered.mount(root);
    check(recovered.active_epoch() == 1 && recovered.search("vc02 baud").found, "12. Adversarial: Shredded superblock_a recovers from superblock_b");

    // 7. Adversarial: 1-bit flip in slab_00.bin -> CRC-32C rejects corrupted record
    if (FILE* f = std::fopen("build/tr_vault_test/vault/smriti/slab_00.bin", "r+b")) {
        std::fseek(f, 34, SEEK_SET);
        int ch = std::fgetc(f);
        std::fseek(f, 34, SEEK_SET);
        std::fputc(ch ^ 0x01, f);
        std::fclose(f);
    }
    tr::SlabVault bitrot;
    bitrot.mount(root);
    check(!bitrot.search("vc02 baud").found, "13. Adversarial: 1-bit slab bit-rot rejected by CRC-32C");

    std::printf("SLICE 2B (VAULT) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
