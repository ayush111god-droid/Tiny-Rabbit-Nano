#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d01_core_a.hpp"

namespace tr::d01 {

// D01P21 & D01P22: Pratyahara 2-byte symbol range compression (up to 64 symbols)
struct PratyaharaRange { uint8_t start; uint8_t stop; };

struct PratyaharaTable {
    static uint64_t to_mask(PratyaharaRange r) {
        if (r.start > r.stop || r.stop >= 64) return 0ULL;
        uint8_t width = static_cast<uint8_t>(r.stop - r.start + 1u);
        uint64_t ones = (width == 64) ? ~0ULL : ((1ULL << width) - 1ULL);
        return ones << r.start;
    }
    static bool contains(PratyaharaRange r, uint8_t sym) {
        return sym < 64 && ((to_mask(r) >> sym) & 1ULL) != 0ULL;
    }
};

// D01P23, D01P24, D01P25, D01P26: Anuvrtti (context inheritance) + Apavada (specific overrides general)
struct RuleScope { uint32_t inherited_mask = 0; };

struct PaniniRule {
    uint16_t rule_id = 0;
    uint32_t match_mask = 0;
    uint16_t action_id = 0;
    uint8_t  specificity = 0; // Apavada: higher specificity wins
    bool     active = false;
};

template <size_t MAX_RULES>
struct PaniniRuleEngine {
    PaniniRule rules[MAX_RULES]{};
    size_t count = 0;

    bool add_rule(uint16_t id, RuleScope parent, uint32_t local_mask, uint16_t action, uint8_t spec) {
        if (count >= MAX_RULES) return false;
        rules[count++] = {id, parent.inherited_mask | local_mask, action, spec, true};
        return true;
    }

    // Returns best matching action_id via Apavada (highest specificity, then latest rule_id)
    Result<uint16_t> resolve(uint32_t ctx_bits) const {
        bool found = false;
        uint16_t best_act = 0, best_id = 0;
        uint8_t best_spec = 0;
        for (size_t i = 0; i < count; ++i) {
            const auto& r = rules[i];
            if (!r.active) continue;
            if ((ctx_bits & r.match_mask) == r.match_mask) {
                if (!found || r.specificity > best_spec || (r.specificity == best_spec && r.rule_id > best_id)) {
                    found = true; best_act = r.action_id; best_spec = r.specificity; best_id = r.rule_id;
                }
            }
        }
        return found ? Result<uint16_t>{ErrorCode::OK, best_act} : Result<uint16_t>{ErrorCode::ERR_INVALID, 0};
    }
};

// D01P27 & D01P28: Panini-Backus constrained FSM token validator & logit masker
struct FsmTransition { uint8_t from; PratyaharaRange allowed; uint8_t to; };

template <size_t MAX_EDGES>
struct PaniniFsm {
    FsmTransition edges[MAX_EDGES]{};
    size_t count = 0;
    uint8_t state = 0;

    bool add_edge(uint8_t from, PratyaharaRange r, uint8_t to) {
        if (count >= MAX_EDGES) return false;
        edges[count++] = {from, r, to};
        return true;
    }
    bool is_allowed(uint8_t sym) const {
        for (size_t i = 0; i < count; ++i)
            if (edges[i].from == state && PratyaharaTable::contains(edges[i].allowed, sym)) return true;
        return false;
    }
    bool step(uint8_t sym) {
        for (size_t i = 0; i < count; ++i) {
            if (edges[i].from == state && PratyaharaTable::contains(edges[i].allowed, sym)) {
                state = edges[i].to; return true;
            }
        }
        return false;
    }
    void mask_logits(float* logits, uint8_t vocab_n) const {
        if (!logits) return;
        for (uint8_t s = 0; s < vocab_n && s < 64; ++s)
            if (!is_allowed(s)) logits[s] = -1e30f;
    }
};

// D01P29, D01P30, D01P31: Deterministic EventPacket & Ring EventBus
enum class EventKind : uint8_t { BOOT = 1, QUERY = 2, TOOL_CALL = 3, EXPERIENCE = 4, FAULT = 5, EVOLVE = 6, WATCHDOG = 7 };

struct EventPacket {
    EventKind kind;
    CorePin   src;
    CorePin   dst;
    uint32_t  ts_ms;
    uint64_t  payload;
};

template <size_t N>
struct EventBus {
    StaticRing<EventPacket, N> q{};
    uint32_t dropped = 0;
    bool publish(const EventPacket& e) { if (!q.push(e)) { ++dropped; return false; } return true; }
    bool consume(EventPacket& out) { return q.pop(out); }
};

// D01P36: Wrap-safe monotonic clock delta
inline uint32_t elapsed_ms(uint32_t now_ms, uint32_t prev_ms) { return now_ms - prev_ms; }

// D01P32 & D01P33: Zero-malloc Cooperative Scheduler
using TaskFn = void (*)(uint32_t now_ms, void* ctx);
struct TaskSlot { uint8_t id; CorePin pin; uint32_t period_ms; uint32_t last_ms; bool enabled; TaskFn fn; void* ctx; };

template <size_t MAX_TASKS>
struct CoopScheduler {
    TaskSlot tasks[MAX_TASKS]{};
    size_t count = 0;
    bool add(uint8_t id, CorePin pin, uint32_t period_ms, TaskFn fn, void* ctx = nullptr) {
        if (count >= MAX_TASKS || !fn || period_ms == 0) return false;
        tasks[count++] = {id, pin, period_ms, 0, true, fn, ctx};
        return true;
    }
    uint32_t tick(uint32_t now_ms) {
        uint32_t ran = 0;
        for (size_t i = 0; i < count; ++i) {
            auto& t = tasks[i];
            if (t.enabled && elapsed_ms(now_ms, t.last_ms) >= t.period_ms) {
                t.last_ms = now_ms; t.fn(now_ms, t.ctx); ++ran;
            }
        }
        return ran;
    }
};

// D01P34: Ghanapatha dual-pass (forward + reverse) integrity seal
struct GhanapathaCheck {
    uint64_t fwd = 0, rev = 0;
    static GhanapathaCheck compute(const uint8_t* data, size_t len) {
        uint64_t f = fnv1a_64(data, len);
        uint64_t r = 14695981039346656037ULL;
        for (size_t i = len; i > 0; --i) { r ^= data[i - 1]; r *= 1099511628211ULL; }
        return {f, r};
    }
    bool verify(const uint8_t* data, size_t len) const {
        auto c = compute(data, len);
        return c.fwd == fwd && c.rev == rev;
    }
};

// D01P35: Katapayadi-inspired deterministic phonetic mnemonic hash
inline uint32_t katapayadi_hash(const char* s) {
    if (!s) return 0;
    uint32_t acc = 0, mult = 1;
    for (size_t i = 0; s[i] != '\0' && i < 9; ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + 32);
        if (c >= 'a' && c <= 'z' && c!='a' && c!='e' && c!='i' && c!='o' && c!='u') {
            uint32_t digit = static_cast<uint32_t>((c - 'a') % 10);
            acc += digit * mult; mult *= 10u;
        }
    }
    return acc;
}

// D01P37: Bounded exponential retry backoff
inline uint32_t backoff_delay_ms(uint8_t attempt, uint32_t base_ms = 50u, uint32_t cap_ms = 2000u) {
    if (attempt > 10) return cap_ms;
    uint32_t d = base_ms << attempt;
    return (d > cap_ms) ? cap_ms : d;
}

// D01P38 & D01P39: HealthSnapshot & Sticky Safety FaultLatch
struct HealthSnapshot { uint32_t uptime_ms; size_t arena_used; uint32_t dropped_events; uint16_t rules_active; bool faulted; };

struct FaultLatch {
    bool tripped = false;
    uint32_t code = 0;
    uint64_t unlock_key = 0;
    void init(uint64_t key) { unlock_key = key; tripped = false; code = 0; }
    void trip(uint32_t fault_code) { tripped = true; code = fault_code; }
    bool clear_with_key(uint64_t key) { if (key != unlock_key) return false; tripped = false; code = 0; return true; }
};

// D01P40: Core-B structural self-test
inline bool core_b_self_test() {
    uint8_t sample[4] = {1, 2, 3, 4};
    auto g = GhanapathaCheck::compute(sample, 4);
    return g.verify(sample, 4) && PratyaharaTable::contains({2, 5}, 4) && !PratyaharaTable::contains({2, 5}, 6);
}

} // namespace tr::d01
