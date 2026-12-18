#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>

namespace tr::d01 {

enum class PlatformId : uint8_t { ESP32_MCU = 1, ANDROID_TERMUX = 2, LINUX_DESKTOP = 3, OTHER = 4 };

struct HardwareProfile {
    PlatformId platform;
    uint64_t sram_bytes;
    uint64_t psram_or_ram_bytes;
    uint64_t storage_free_bytes;
    uint16_t cpu_cores;
    uint16_t cpu_mhz;
    bool has_simd;
};

inline HardwareProfile detect_profile() {
#if defined(ESP_PLATFORM) || defined(ARDUINO_ARCH_ESP32)
    return {PlatformId::ESP32_MCU, 520u * 1024u, 4u * 1024u * 1024u, 15ULL << 30, 2, 240, false};
#elif defined(__ANDROID__)
    return {PlatformId::ANDROID_TERMUX, 0, 6ULL << 30, 15ULL << 30, 8, 2200, true};
#else
    return {PlatformId::LINUX_DESKTOP, 0, 16ULL << 30, 64ULL << 30, 8, 3000, true};
#endif
}

struct AdaptiveBudget {
    uint64_t max_arena_bytes;
    uint32_t max_ctx_tokens;
    uint32_t max_strip_bytes;
    uint8_t  quant_bits;
    bool     can_run_heavy_local;
};

inline AdaptiveBudget compute_budget(const HardwareProfile& hw) {
    if (hw.platform == PlatformId::ESP32_MCU || hw.psram_or_ram_bytes <= (8ULL << 20)) {
        uint32_t strip = (hw.psram_or_ram_bytes >= (2ULL << 20)) ? (512u * 1024u) : (32u * 1024u);
        return {256u * 1024u, 256u, strip, 2u, false};
    }
    if (hw.psram_or_ram_bytes < (12ULL << 30)) {
        return {512ULL << 20, 4096u, 4u << 20, 4u, true};
    }
    return {2ULL << 30, 16384u, 16u << 20, 8u, true};
}

inline size_t align_up(size_t n, size_t align) {
    return (align == 0 || (align & (align - 1)) != 0) ? n : ((n + align - 1) & ~(align - 1));
}

struct VajraArena {
    uint8_t* base = nullptr;
    size_t cap = 0, offset = 0, high_water = 0;
    bool init(uint8_t* mem, size_t bytes) {
        if (!mem || bytes == 0) return false;
        base = mem; cap = bytes; offset = 0; high_water = 0; return true;
    }
    void* alloc_aligned(size_t bytes, size_t align = 8) {
        if (!base || bytes == 0) return nullptr;
        size_t pos = align_up(offset, align);
        if (pos > cap || bytes > cap - pos) return nullptr;
        offset = pos + bytes;
        if (offset > high_water) high_water = offset;
        return base + pos;
    }
    void reset() { offset = 0; }
    size_t remaining() const { return cap - offset; }
};

template <typename T, size_t N>
struct StaticRing {
    T buf[N]{};
    size_t head = 0, tail = 0, count = 0;
    bool push(const T& v) { if (count == N) return false; buf[head] = v; head = (head + 1) % N; ++count; return true; }
    bool pop(T& out) { if (count == 0) return false; out = buf[tail]; tail = (tail + 1) % N; --count; return true; }
    bool empty() const { return count == 0; }
    bool full() const { return count == N; }
};

enum class ErrorCode : uint8_t { OK = 0, ERR_OOM = 1, ERR_BOUNDS = 2, ERR_CRC = 3, ERR_LOCKED = 4, ERR_INVALID = 5 };
template <typename T>
struct Result { ErrorCode err; T val; bool ok() const { return err == ErrorCode::OK; } };

inline bool valid_transition_6bit(uint8_t from, uint8_t to) {
    if (from >= 64 || to >= 64 || from == to) return false;
    uint8_t d = static_cast<uint8_t>(from ^ to);
    return (d & (d - 1)) == 0;
}

enum class CorePin : uint8_t { A_SD_IO = 0, A_SHILPA_PSRAM = 1, B_HDC_BLOOM = 2, B_PANINI_MATH = 3, C_VC02_EVOLVE = 4, C_YANTRA_WDT = 5 };
enum class TrilokaTier : uint8_t { L1_SRAM = 1, L2_PSRAM = 2, L3_SD_VAULT = 3 };

inline TrilokaTier select_cache_tier(size_t bytes, uint8_t hotness, const AdaptiveBudget& b) {
    if (bytes <= 16384u && hotness >= 80) return TrilokaTier::L1_SRAM;
    if (bytes <= b.max_strip_bytes && hotness >= 30) return TrilokaTier::L2_PSRAM;
    return TrilokaTier::L3_SD_VAULT;
}

struct ImmutableKernelSeal {
    bool locked = false; uint64_t root_hash = 0;
    void seal(uint64_t hash) { root_hash = hash; locked = true; }
    bool can_mutate_root() const { return !locked; }
};

struct HeartbeatSlot {
    uint32_t last_ms[3] = {0, 0, 0};
    void beat(uint8_t board, uint32_t now_ms) { if (board < 3) last_ms[board] = now_ms; }
    bool is_alive(uint8_t board, uint32_t now_ms, uint32_t timeout_ms = 2000u) const {
        return (board < 3) && (now_ms >= last_ms[board]) && ((now_ms - last_ms[board]) <= timeout_ms);
    }
};

enum CapBit : uint64_t { CAP_TEXT = 1ULL<<0, CAP_MATH = 1ULL<<1, CAP_UBRL_IMG = 1ULL<<2, CAP_UBRL_3D = 1ULL<<3, CAP_AUDIO = 1ULL<<4, CAP_HEAVY_RE = 1ULL<<5, CAP_GLUTTONY = 1ULL<<6 };
enum class RouteDecision : uint8_t { RUN_LOCAL = 1, OFFLOAD_PEER = 2, OFFLINE_CACHE_FALLBACK = 3 };

inline RouteDecision route_capability(uint64_t cap, const HardwareProfile& hw, bool peer_online) {
    bool esp_local_ok = (cap == CAP_TEXT || cap == CAP_MATH || cap == CAP_AUDIO ||
                        (cap == CAP_UBRL_IMG && hw.psram_or_ram_bytes >= (2ULL << 20)));
    if (hw.platform != PlatformId::ESP32_MCU || esp_local_ok) return RouteDecision::RUN_LOCAL;
    return peer_online ? RouteDecision::OFFLOAD_PEER : RouteDecision::OFFLINE_CACHE_FALLBACK;
}

inline uint64_t fnv1a_64(const void* data, size_t len) {
    const auto* p = static_cast<const uint8_t*>(data);
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < len; ++i) { h ^= p[i]; h *= 1099511628211ULL; }
    return h;
}

inline bool kernel_self_check(const HardwareProfile& hw, const ImmutableKernelSeal& seal) {
    auto b = compute_budget(hw);
    return b.max_arena_bytes > 0 && b.max_ctx_tokens >= 256u && seal.locked && seal.root_hash != 0;
}

} // namespace tr::d01
