#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cctype>

namespace tr {

class ShuddhiPipe {
public:
    struct Pair { const char* src; const char* dst; };

    static constexpr Pair LEXICON[] = {
        {"kya", "what"}, {"hai", "is"}, {"h", "is"}, {"batao", "explain"},
        {"banao", "create"}, {"karo", "do"}, {"nahi", "not"}, {"ni", "not"},
        {"chal", "working"}, {"rha", "running"}, {"raha", "running"},
        {"hisab", "calculate"}, {"kitna", "how much"}, {"kaise", "how"},
        {"mera", "my"}, {"meri", "my"}, {"bhai", "bro"}, {"yaad", "remember"},
        {"rakho", "save"}, {"bhool", "forget"}, {"sahi", "correct"},
        {"galat", "wrong"}, {"madad", "help"}, {"chalao", "run"},
        {"teh", "the"}, {"helo", "hello"}, {"plz", "please"}, {"pls", "please"},
        {"wht", "what"}, {"hw", "how"}, {"calcuate", "calculate"},
        {"calulate", "calculate"}, {"interfernce", "inference"},
        {"enchantment", "enhancement"}, {"enchantments", "enhancements"},
        {"grammer", "grammar"}, {"speling", "spelling"},
        {"esp32cam", "esp32-cam"}, {"memry", "memory"}, {"vualt", "vault"},
        {"rolback", "rollback"}, {"circut", "circuit"}, {"resiter", "resistor"},
        {"voltge", "voltage"}, {"curret", "current"}, {"powr", "power"}
    };

    static bool enhance(const char* raw, char* out, size_t out_cap, bool* modified = nullptr) {
        if (!raw || !out || out_cap < 2) return false;
        size_t op = 0;
        bool changed = false;
        const char* p = raw;

        while (*p && op < out_cap - 1) {
            if (std::isspace(static_cast<unsigned char>(*p))) {
                if (op > 0 && out[op - 1] != ' ' && op < out_cap - 1) out[op++] = ' ';
                while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
                continue;
            }
            if (!std::isalnum(static_cast<unsigned char>(*p)) && *p != '_' && *p != '-') {
                out[op++] = *p++;
                continue;
            }

            char word[48], lower[48];
            size_t wl = 0;
            while (*p && (std::isalnum(static_cast<unsigned char>(*p)) || *p == '_' || *p == '-') && wl < 47) {
                word[wl] = *p;
                lower[wl] = static_cast<char>(std::tolower(static_cast<unsigned char>(*p)));
                ++wl; ++p;
            }
            word[wl] = '\0';
            lower[wl] = '\0';

            const char* repl = word;
            for (const auto& e : LEXICON) {
                if (std::strcmp(lower, e.src) == 0) { repl = e.dst; changed = true; break; }
            }
            size_t rl = std::strlen(repl);
            if (op + rl >= out_cap) rl = out_cap - 1 - op;
            std::memcpy(out + op, repl, rl);
            op += rl;
        }
        while (op > 0 && out[op - 1] == ' ') --op;
        out[op] = '\0';
        if (modified) *modified = changed;
        return op > 0;
    }
};

} // namespace tr
