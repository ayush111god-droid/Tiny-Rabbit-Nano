#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cctype>

namespace tr {

struct HDCVector {
    static constexpr size_t WORDS = 32; // 32 * 64 = 2048 bits = 256 bytes
    uint64_t w[WORDS];

    void clear() { std::memset(w, 0, sizeof(w)); }

    static inline uint64_t splitmix64(uint64_t& x) {
        uint64_t z = (x += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    static HDCVector from_token(const char* tok, size_t len) {
        HDCVector v;
        uint64_t seed = 0xCBF29CE484222325ULL;
        for (size_t i = 0; i < len; ++i) {
            seed ^= static_cast<uint8_t>(std::tolower(static_cast<unsigned char>(tok[i])));
            seed *= 0x100000001B3ULL;
        }
        for (size_t i = 0; i < WORDS; ++i) v.w[i] = splitmix64(seed);
        return v;
    }

    static HDCVector bind(const HDCVector& a, const HDCVector& b) {
        HDCVector r;
        for (size_t i = 0; i < WORDS; ++i) r.w[i] = a.w[i] ^ b.w[i];
        return r;
    }

    HDCVector permute() const {
        HDCVector r;
        uint64_t carry = w[WORDS - 1] >> 63;
        for (size_t i = 0; i < WORDS; ++i) {
            uint64_t next = w[i] >> 63;
            r.w[i] = (w[i] << 1) | carry;
            carry = next;
        }
        return r;
    }

    float similarity(const HDCVector& other) const {
        uint32_t diff = 0;
        for (size_t i = 0; i < WORDS; ++i) {
            diff += static_cast<uint32_t>(__builtin_popcountll(w[i] ^ other.w[i]));
        }
        return 1.0f - (static_cast<float>(diff) / 2048.0f);
    }

    static HDCVector encode_text(const char* text) {
        int16_t acc[2048];
        std::memset(acc, 0, sizeof(acc));
        size_t count = 0;
        const char* p = text ? text : "";
        while (*p && count < 48) {
            while (*p && !std::isalnum(static_cast<unsigned char>(*p))) ++p;
            const char* start = p;
            while (*p && std::isalnum(static_cast<unsigned char>(*p))) ++p;
            size_t len = static_cast<size_t>(p - start);
            if (len < 2) continue;
            HDCVector tv = from_token(start, len);
            for (size_t wi = 0; wi < WORDS; ++wi) {
                uint64_t word = tv.w[wi];
                for (size_t b = 0; b < 64; ++b) {
                    acc[wi * 64 + b] += ((word >> b) & 1ULL) ? 1 : -1;
                }
            }
            ++count;
        }
        HDCVector out;
        out.clear();
        if (count == 0) return out;
        for (size_t wi = 0; wi < WORDS; ++wi) {
            uint64_t word = 0;
            for (size_t b = 0; b < 64; ++b) {
                int16_t s = acc[wi * 64 + b];
                if (s > 0 || (s == 0 && ((wi + b) & 1u))) word |= (1ULL << b);
            }
            out.w[wi] = word;
        }
        return out;
    }
};

} // namespace tr
