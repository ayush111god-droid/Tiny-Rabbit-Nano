#include <cstdio>
#include "../domains/01_core_architecture/parts/d01_core_c.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }

int main() {
    using namespace tr::d01;

    ThermalGuard tg;
    chk(tg.throttle_pct(60) == 0 && tg.throttle_pct(78) > 50 && tg.must_halt(85), "01. ThermalGuard throttles & halts at 85C");

    DualBankSlot bank;
    bank.stage_write(2);
    chk(bank.commit() && bank.active == 1 && bank.gen[1] == 2, "02. KALACHAKRA DualBank commits new generation");
    bank.rollback();
    chk(bank.active == 0 && bank.gen[0] == 1, "03. KALACHAKRA DualBank rolls back cleanly to Bank A");
    bank.stage_write(1);
    chk(!bank.commit(), "04. Adversarial: stale generation commit rejected");

    const uint8_t pkt[4] = {'T','R','N','1'};
    uint16_t c1 = crc16_ccitt(pkt, 4);
    const uint8_t bad[4] = {'T','R','N','2'};
    chk(c1 != 0 && c1 != crc16_ccitt(bad, 4), "05. CRC-16 detects single-byte corruption");

    BloomFilter256 bf;
    bf.insert("AKM3", 4);
    chk(bf.maybe_contains("AKM3", 4) && !bf.maybe_contains("UNKNOWN_KEY_99", 14), "06. SHUNYA-BLOOM matches inserted & rejects absent key");

    LruSlot<uint32_t, uint32_t, 2> lru; uint32_t val = 0;
    lru.put(1, 100); lru.put(2, 200); lru.get(1, val); lru.put(3, 300); // evicts key 2
    chk(lru.get(1, val) && val == 100 && !lru.get(2, val) && lru.get(3, val) && val == 300, "07. TRILOKA L1 LRU evicts least-recently-used key");

    QuotaMeter q{1000, 0};
    chk(q.consume(600) && !q.consume(500) && q.remaining() == 400, "08. QuotaMeter blocks over-budget write");

    uint8_t le[4] = {}; write_u32_le(le, 0x12345678u);
    chk(read_u32_le(le) == 0x12345678u, "09. Portable little-endian codec round-trips exact u32");

    uint8_t secret[8] = {1,2,3,4,5,6,7,8}; secure_zero(secret, 8);
    chk(secret[0] == 0 && secret[7] == 0, "10. SecureZero wipes key buffer");

    TelemetryCounter tc; tc.record(10); tc.record(30);
    RingLogger<4> rl; rl.append(100, 1, 2);
    chk(tc.avg() == 20 && rl.total == 1 && VersionTag{3,1,0}.compatible({3,0,9}), "11. Telemetry, RingLogger & VersionTag verified");

    chk(domain01_full_lock(detect_profile()), "12. Domain01Lock passes full 10k-op arena/Panini/Bloom benches");

    std::printf("PHASE 003 (D01-C PARTS 41-60) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
