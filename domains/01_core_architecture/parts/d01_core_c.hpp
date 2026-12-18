#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include "d01_core_b.hpp"

namespace tr::d01 {

// D01P41 & D01P42: PowerMode & ThermalGuard
enum class PowerMode : uint8_t { ACTIVE = 1, IDLE_SELFPLAY = 2, SLEEP_CONSOLIDATE = 3, LOW_BATTERY = 4 };

struct ThermalGuard {
    int16_t warn_c = 70, halt_c = 85;
    uint8_t throttle_pct(int16_t temp_c) const {
        if (temp_c >= halt_c) return 100;
        if (temp_c <= warn_c) return 0;
        return static_cast<uint8_t>(((temp_c - warn_c) * 100) / (halt_c - warn_c));
    }
    bool must_halt(int16_t temp_c) const { return temp_c >= halt_c; }
};

// D01P43: KALACHAKRA A/B Dual-Bank atomic commit & rollback
struct DualBankSlot {
    uint8_t active = 0; // 0 = Bank A, 1 = Bank B
    uint32_t gen[2] = {1, 0};
    bool committed[2] = {true, false};
    uint8_t staging() const { return static_cast<uint8_t>(active ^ 1u); }
    void stage_write(uint32_t next_gen) { uint8_t s = staging(); gen[s] = next_gen; committed[s] = false; }
    bool commit() { uint8_t s = staging(); if (gen[s] <= gen[active]) return false; committed[s] = true; active = s; return true; }
    void rollback() { uint8_t prev = staging(); if (committed[prev]) active = prev; }
};

// D01P44: Fast CRC-16/CCITT-FALSE
inline uint16_t crc16_ccitt(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8;
        for (int b = 0; b < 8; ++b) crc = (crc & 0x8000u) ? static_cast<uint16_t>((crc << 1) ^ 0x1021u) : static_cast<uint16_t>(crc << 1);
    }
    return crc;
}

// D01P45: 256-bit fixed Bitset
struct Bitset256 {
    uint64_t w[4] = {0, 0, 0, 0};
    void set(uint8_t bit) { w[bit >> 6] |= (1ULL << (bit & 63)); }
    void clear(uint8_t bit) { w[bit >> 6] &= ~(1ULL << (bit & 63)); }
    bool test(uint8_t bit) const { return ((w[bit >> 6] >> (bit & 63)) & 1ULL) != 0ULL; }
    uint32_t popcount() const {
        uint32_t c = 0;
        for (int i = 0; i < 4; ++i) c += static_cast<uint32_t>(__builtin_popcountll(w[i]));
        return c;
    }
};

// D01P46: SHUNYA-BLOOM 256-bit double-hashed Bloom filter
struct BloomFilter256 {
    Bitset256 bits{};
    void insert(const void* data, size_t len) {
        uint64_t h = fnv1a_64(data, len);
        bits.set(static_cast<uint8_t>(h & 0xFFu));
        bits.set(static_cast<uint8_t>((h >> 16) & 0xFFu));
        bits.set(static_cast<uint8_t>((h >> 32) & 0xFFu));
    }
    bool maybe_contains(const void* data, size_t len) const {
        uint64_t h = fnv1a_64(data, len);
        return bits.test(static_cast<uint8_t>(h & 0xFFu)) &&
               bits.test(static_cast<uint8_t>((h >> 16) & 0xFFu)) &&
               bits.test(static_cast<uint8_t>((h >> 32) & 0xFFu));
    }
};

// D01P47: TRILOKA-CACHE fixed-capacity L1 LRU
template <typename K, typename V, size_t N>
struct LruSlot {
    K keys[N]{}; V vals[N]{}; uint32_t stamp[N]{}; bool used[N]{};
    uint32_t tick = 0, hits = 0, misses = 0;
    void put(K k, V v) {
        ++tick; size_t victim = 0; uint32_t oldest = 0xFFFFFFFFu;
        for (size_t i = 0; i < N; ++i) {
            if (used[i] && keys[i] == k) { vals[i] = v; stamp[i] = tick; return; }
            if (!used[i]) { keys[i] = k; vals[i] = v; stamp[i] = tick; used[i] = true; return; }
            if (stamp[i] < oldest) { oldest = stamp[i]; victim = i; }
        }
        keys[victim] = k; vals[victim] = v; stamp[victim] = tick;
    }
    bool get(K k, V& out) {
        ++tick;
        for (size_t i = 0; i < N; ++i) {
            if (used[i] && keys[i] == k) { stamp[i] = tick; out = vals[i]; ++hits; return true; }
        }
        ++misses; return false;
    }
};

// D01P48 & D01P49: QuotaMeter & TelemetryCounter
struct QuotaMeter {
    uint64_t limit = 0, used = 0;
    bool consume(uint64_t n) { if (n > limit - used) return false; used += n; return true; }
    void reset() { used = 0; }
    uint64_t remaining() const { return limit - used; }
};

struct TelemetryCounter {
    uint64_t sum = 0, count = 0; uint32_t min_v = 0xFFFFFFFFu, max_v = 0;
    void record(uint32_t v) { sum += v; ++count; if (v < min_v) min_v = v; if (v > max_v) max_v = v; }
    uint32_t avg() const { return count ? static_cast<uint32_t>(sum / count) : 0u; }
};

// D01P50, D01P51, D01P52: VersionTag, EndianCodec, SecureZero
struct VersionTag {
    uint8_t maj, min, pat;
    bool compatible(VersionTag o) const { return maj == o.maj && min >= o.min; }
};

inline void write_u32_le(uint8_t* p, uint32_t v) { p[0]=v&0xFFu; p[1]=(v>>8)&0xFFu; p[2]=(v>>16)&0xFFu; p[3]=(v>>24)&0xFFu; }
inline uint32_t read_u32_le(const uint8_t* p) { return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24); }
inline void secure_zero(void* ptr, size_t n) { volatile uint8_t* p = static_cast<volatile uint8_t*>(ptr); for (size_t i=0;i<n;++i) p[i]=0; }

// D01P53, D01P54, D01P55: RingLogger, BudgetWatch, BootSequence
struct AuditEntry { uint32_t ts_ms; uint16_t code; uint16_t detail; };
template <size_t N>
struct RingLogger {
    AuditEntry log[N]{}; size_t idx = 0, total = 0;
    void append(uint32_t ts, uint16_t code, uint16_t detail) { log[idx] = {ts, code, detail}; idx = (idx + 1) % N; ++total; }
};

inline bool budget_within_cap(const VajraArena& a, const AdaptiveBudget& b) { return a.high_water <= b.max_arena_bytes; }

enum class BootStage : uint8_t { DETECT = 1, SEAL = 2, SELF_TEST = 3, READY = 4 };
inline BootStage run_boot_sequence(const HardwareProfile& hw, ImmutableKernelSeal& seal) {
    if (!seal.locked) seal.seal(fnv1a_64(&hw, sizeof(hw)));
    if (!kernel_self_check(hw, seal) || !core_b_self_test()) return BootStage::SELF_TEST;
    return BootStage::READY;
}

// D01P56–D01P60: Deterministic Core Benchmarks & Domain01Lock
struct CoreBenchResult { uint32_t ops; uint64_t checksum; bool passed; };

inline CoreBenchResult run_arena_bench() {
    static uint8_t buf[256]; VajraArena a; a.init(buf, sizeof(buf)); uint64_t acc = 0;
    for (uint32_t i = 0; i < 10000; ++i) { a.reset(); void* p = a.alloc_aligned(64, 8); if (!p) return {i, 0, false}; acc += a.offset; }
    return {10000, acc, acc == 640000ULL};
}

inline CoreBenchResult run_panini_bench() {
    PaniniRuleEngine<4> eng; eng.add_rule(1, {1}, 0, 10, 1); eng.add_rule(2, {1}, 2, 20, 5); uint64_t acc = 0;
    for (uint32_t i = 0; i < 10000; ++i) { auto r = eng.resolve((i & 1u) ? 3u : 1u); acc += r.val; }
    return {10000, acc, acc == 150000ULL};
}

inline CoreBenchResult run_bloom_lru_bench() {
    BloomFilter256 bf; LruSlot<uint32_t, uint32_t, 4> lru; uint32_t k = 7, out = 0;
    bf.insert(&k, sizeof(k)); lru.put(7, 777);
    bool ok = bf.maybe_contains(&k, sizeof(k)) && lru.get(7, out) && out == 777;
    return {2, out, ok};
}

inline bool domain01_full_lock(const HardwareProfile& hw) {
    ImmutableKernelSeal s;
    return run_boot_sequence(hw, s) == BootStage::READY && run_arena_bench().passed && run_panini_bench().passed && run_bloom_lru_bench().passed;
}

} // namespace tr::d01
