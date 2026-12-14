#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <cctype>
#include "tr_config.hpp"
#include "tr_shuddhi.hpp"
#include "tr_vedic_math.hpp"
#include "tr_slab_vault.hpp"

namespace tr {

constexpr size_t MAX_MACRO_ITEMS = 32;

enum class VoiceStyle : uint8_t {
    BUDDY    = 0,
    ENGINEER = 1,
    TEACHER  = 2
};

struct RuntimeSettings {
    VoiceStyle style        = VoiceStyle::BUDDY;
    uint8_t    quant_bits   = 2;    // 2 (~1.58-bit), 4, or 8
    uint8_t    temp_x100    = 65;   // 0..100
    uint8_t    sleep_mode   = 1;    // 0=Rajas(240MHz), 1=Sattva(Auto), 2=Tamas(Eco)
    bool       screen_mode  = false;
};

struct EngineResponse {
    uint8_t gear_used;              // 1=Reflex/Math, 2=Vault, 0=Abstain
    bool    prompt_enhanced;
    bool    abstained;
    bool    conflict_flagged;
    float   confidence;
    char    cleaned_prompt[MAX_TEXT_BUF];
    char    reply[MAX_TEXT_BUF];
};

// ============================================================================
// TINY RABBIT : NANO v3.1 CORE ORCHESTRATOR
// ============================================================================
class TinyRabbitEngine {
public:
    struct SkillMacro {
        char trigger[48];
        char action[192];
    };

    TinyRabbitEngine() : macro_count_(0) {
        std::memset(macros_, 0, sizeof(macros_));
    }

    bool init(const char* vault_root) {
        return vault_.mount(vault_root);
    }

    SlabVault&       vault() { return vault_; }
    RuntimeSettings& settings() { return settings_; }

    bool register_macro(const char* trigger, const char* action) {
        if (!trigger || !action || !*trigger || macro_count_ >= MAX_MACRO_ITEMS) return false;
        std::snprintf(macros_[macro_count_].trigger, 48, "%.47s", trigger);
        std::snprintf(macros_[macro_count_].action, 192, "%.191s", action);
        ++macro_count_;
        return true;
    }

    // Pipeline: SHUDDHI-PIPE -> Owner Lock -> Learn/Remember -> .sutra Macros -> Gear 1 Math -> Gear 2 Vault -> VIVEKA-ABSTAIN
    EngineResponse ask(const char* raw_input) {
        EngineResponse out{};
        if (!raw_input || !*raw_input) {
            std::snprintf(out.reply, sizeof(out.reply), "Empty input. Ask me anything.");
            return out;
        }

        // 1. SHUDDHI-PIPE Prompt, Spelling & Hinglish Enhancement
        ShuddhiPipe::enhance(raw_input, out.cleaned_prompt, sizeof(out.cleaned_prompt), &out.prompt_enhanced);
        const char* q = out.cleaned_prompt;

        // 2. Immutable Owner Lock Protection
        if (contains_ci(q, "change owner") || contains_ci(q, "set owner") || contains_ci(q, "overwrite owner")) {
            out.gear_used  = 1;
            out.confidence = 1.0f;
            std::snprintf(out.reply, sizeof(out.reply),
                "Blocked by Hardware Owner Lock: Owner is permanently sealed as %s.", OWNER_NAME);
            return out;
        }
        if (contains_ci(q, "who is your owner") || contains_ci(q, "who created you") || contains_ci(q, "owner")) {
            out.gear_used  = 1;
            out.confidence = 1.0f;
            std::snprintf(out.reply, sizeof(out.reply),
                "%s (%s) is owned by %s.", SYSTEM_NAME, SYSTEM_VERSION, OWNER_NAME);
            return out;
        }

        // 3. Explicit Learning Command: "learn k = v" / "remember k = v" / "save k = v"
        if (starts_with_ci(q, "learn ") || starts_with_ci(q, "remember ") || starts_with_ci(q, "save ")) {
            const char* eq = std::strchr(q, '=');
            if (eq) {
                const char* kstart = std::strchr(q, ' ') + 1;
                while (*kstart == ' ') ++kstart;
                size_t klen = (eq > kstart) ? static_cast<size_t>(eq - kstart) : 0;
                char key[48];
                while (klen > 0 && kstart[klen - 1] == ' ') --klen;
                if (klen >= sizeof(key)) klen = sizeof(key) - 1;
                std::memcpy(key, kstart, klen);
                key[klen] = '\0';

                const char* vstart = eq + 1;
                while (*vstart == ' ') ++vstart;

                if (klen > 0 && *vstart) {
                    MemoryPlane plane = starts_with_ci(q, "remember ") ? MemoryPlane::MAG : MemoryPlane::SEMANTIC;
                    bool conflict = false;
                    char old_val[MAX_TEXT_BUF] = {};
                    if (vault_.put(key, vstart, plane, 120, &conflict, old_val, sizeof(old_val))) {
                        out.gear_used        = 1;
                        out.confidence       = 1.0f;
                        out.conflict_flagged = conflict;
                        if (conflict) {
                            std::snprintf(out.reply, sizeof(out.reply),
                                "TRUTH-DIFF Conflict on '%.47s': Old=[%.140s] vs New=[%.140s]. Saved in Epoch %u (run rollback to revert).",
                                key, old_val, vstart, vault_.active_epoch());
                        } else {
                            std::snprintf(out.reply, sizeof(out.reply),
                                "Stored '%.47s' in %s (Epoch %u, LZ4+CRC32C verified).",
                                key, plane == MemoryPlane::MAG ? "MAG-Encrypted" : "SMRITI", vault_.active_epoch());
                        }
                        return out;
                    }
                }
            }
        }

        // 4. Procedural .sutra Skill Macro 1-Step Execution
        for (size_t i = 0; i < macro_count_; ++i) {
            if (contains_ci(q, macros_[i].trigger)) {
                out.gear_used  = 1;
                out.confidence = 1.0f;
                std::snprintf(out.reply, sizeof(out.reply), "[SUTRA-MACRO] %.191s", macros_[i].action);
                return out;
            }
        }

        // 5. Gear 1: Execution-First Exact Math & Circuit Evaluator (SUTRA-VM)
        if (VedicMathEngine::looks_like_math(q)) {
            auto mr = VedicMathEngine::evaluate(q);
            if (mr.ok) {
                char num[64];
                VedicMathEngine::format_value(mr.value, num, sizeof(num));
                out.gear_used  = 1;
                out.confidence = 1.0f;
                if (settings_.style == VoiceStyle::BUDDY) {
                    std::snprintf(out.reply, sizeof(out.reply), "Exact answer: %s (verified by SUTRA-VM).", num);
                } else {
                    std::snprintf(out.reply, sizeof(out.reply), "%s", num);
                }
                return out;
            }
        }

        // 6. Gear 2: CHAKRA-FS v3 Slab Vault Hybrid Retrieval (Lexical + 2,048-bit HDC)
        auto vr = vault_.search(q);
        if (vr.found) {
            out.gear_used  = 2;
            out.confidence = vr.confidence;
            if (settings_.style == VoiceStyle::TEACHER) {
                std::snprintf(out.reply, sizeof(out.reply), "From verified memory (%.47s): %.420s", vr.key, vr.value);
            } else {
                std::snprintf(out.reply, sizeof(out.reply), "%s", vr.value);
            }
            return out;
        }

        // 7. VIVEKA-ABSTAIN: Zero Hallucination + Autonomous Curiosity Queue Logging
        out.gear_used  = 0;
        out.abstained  = true;
        out.confidence = 0.0f;
        vault_.log_curiosity(q);
        std::snprintf(out.reply, sizeof(out.reply),
            "I don't have verified knowledge on \"%.200s\" yet. Logged to Curiosity Queue (#%u) for next EVOLVE/GLUTTONY cycle.",
            q, static_cast<unsigned>(vault_.curiosity_count()));
        return out;
    }

    // TINY-MCP Lightweight JSON-RPC 2.0 Local Hardware/Vault Endpoint
    bool handle_mcp_json(const char* req, char* out_json, size_t out_cap) {
        if (!req || !out_json || out_cap < 64) return false;
        if (std::strstr(req, "\"sys.status\"")) {
            std::snprintf(out_json, out_cap,
                "{\"jsonrpc\":\"2.0\",\"result\":{\"name\":\"%s\",\"version\":\"%s\",\"owner\":\"%s\",\"epoch\":%u,\"records\":%u,\"curiosity\":%u,\"quant_bits\":%u}}",
                SYSTEM_NAME, SYSTEM_VERSION, OWNER_NAME,
                vault_.active_epoch(), vault_.record_count(),
                static_cast<unsigned>(vault_.curiosity_count()),
                static_cast<unsigned>(settings_.quant_bits));
            return true;
        }
        if (std::strstr(req, "\"owner.verify\"")) {
            std::snprintf(out_json, out_cap,
                "{\"jsonrpc\":\"2.0\",\"result\":{\"owner\":\"%s\",\"locked\":true,\"magic\":\"0x%08X\"}}",
                OWNER_NAME, OWNER_LOCK_MAGIC);
            return true;
        }
        if (std::strstr(req, "\"memory.rollback\"")) {
            bool ok = vault_.rollback_epoch();
            std::snprintf(out_json, out_cap,
                "{\"jsonrpc\":\"2.0\",\"result\":{\"rolled_back\":%s,\"active_epoch\":%u}}",
                ok ? "true" : "false", vault_.active_epoch());
            return true;
        }
        if (std::strstr(req, "\"math.eval\"") || std::strstr(req, "\"vault.ask\"")) {
            char q[256] = {};
            if (extract_json_field(req, "query", q, sizeof(q))) {
                auto r = ask(q);
                char esc[MAX_TEXT_BUF * 2] = {};
                json_escape(r.reply, esc, sizeof(esc));
                std::snprintf(out_json, out_cap,
                    "{\"jsonrpc\":\"2.0\",\"result\":{\"gear\":%u,\"abstained\":%s,\"confidence\":%.2f,\"reply\":\"%s\"}}",
                    static_cast<unsigned>(r.gear_used), r.abstained ? "true" : "false", r.confidence, esc);
                return true;
            }
        }
        std::snprintf(out_json, out_cap, "{\"jsonrpc\":\"2.0\",\"error\":{\"code\":-32601,\"message\":\"Method not found\"}}");
        return false;
    }

private:
    SlabVault       vault_;
    RuntimeSettings settings_;
    SkillMacro      macros_[MAX_MACRO_ITEMS];
    size_t          macro_count_;

    static bool contains_ci(const char* hay, const char* needle) {
        if (!hay || !needle || !*needle) return false;
        size_t nlen = std::strlen(needle);
        for (const char* p = hay; *p; ++p) {
            size_t i = 0;
            while (i < nlen && p[i] &&
                   std::tolower(static_cast<unsigned char>(p[i])) == std::tolower(static_cast<unsigned char>(needle[i]))) {
                ++i;
            }
            if (i == nlen) return true;
        }
        return false;
    }

    static bool starts_with_ci(const char* s, const char* prefix) {
        while (*prefix) {
            if (!*s || std::tolower(static_cast<unsigned char>(*s)) != std::tolower(static_cast<unsigned char>(*prefix)))
                return false;
            ++s; ++prefix;
        }
        return true;
    }

    static bool extract_json_field(const char* json, const char* key, char* out, size_t cap) {
        char pat[64];
        std::snprintf(pat, sizeof(pat), "\"%s\"", key);
        const char* p = std::strstr(json, pat);
        if (!p) return false;
        p = std::strchr(p + std::strlen(pat), ':');
        if (!p) return false;
        p = std::strchr(p, '"');
        if (!p) return false;
        ++p;
        size_t i = 0;
        while (*p && *p != '"' && i < cap - 1) out[i++] = *p++;
        out[i] = '\0';
        return i > 0;
    }

    static void json_escape(const char* in, char* out, size_t cap) {
        size_t o = 0;
        for (size_t i = 0; in[i] && o + 2 < cap; ++i) {
            if (in[i] == '"' || in[i] == '\\') out[o++] = '\\';
            out[o++] = in[i];
        }
        out[o] = '\0';
    }
};

} // namespace tr
