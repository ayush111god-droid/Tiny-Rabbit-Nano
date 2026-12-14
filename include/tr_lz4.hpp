#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>

namespace tr {

class TinyLZ4 {
public:
    static constexpr size_t HASH_LOG  = 10;              // 1024 * 2B = 2 KB stack
    static constexpr size_t HASH_SIZE = (1u << HASH_LOG);
    static constexpr size_t MIN_MATCH = 4;

    static size_t compress(const uint8_t* src, size_t src_len, uint8_t* dst, size_t dst_cap) {
        if (!src || !dst || src_len == 0 || src_len > 65535 || dst_cap < 8) return 0;

        dst[0] = static_cast<uint8_t>(src_len & 0xFF);
        dst[1] = static_cast<uint8_t>((src_len >> 8) & 0xFF);
        dst[2] = static_cast<uint8_t>((src_len >> 16) & 0xFF);
        dst[3] = static_cast<uint8_t>((src_len >> 24) & 0xFF);

        uint16_t htab[HASH_SIZE];
        std::memset(htab, 0xFF, sizeof(htab));

        size_t ip = 0, anchor = 0, op = 4;
        const size_t mflimit = (src_len > 12) ? (src_len - 12) : 0;

        auto write_len = [&](size_t v) -> bool {
            while (v >= 255) {
                if (op >= dst_cap) return false;
                dst[op++] = 255;
                v -= 255;
            }
            if (op >= dst_cap) return false;
            dst[op++] = static_cast<uint8_t>(v);
            return true;
        };

        while (ip < mflimit) {
            uint32_t seq = static_cast<uint32_t>(src[ip])
                         | (static_cast<uint32_t>(src[ip + 1]) << 8)
                         | (static_cast<uint32_t>(src[ip + 2]) << 16)
                         | (static_cast<uint32_t>(src[ip + 3]) << 24);
            uint32_t h = ((seq * 2654435761u) >> (32 - HASH_LOG)) & (HASH_SIZE - 1);
            uint16_t ref = htab[h];
            htab[h] = static_cast<uint16_t>(ip);

            if (ref != 0xFFFF && ip > ref && (ip - ref) < 65535 &&
                src[ref] == src[ip] && src[ref + 1] == src[ip + 1] &&
                src[ref + 2] == src[ip + 2] && src[ref + 3] == src[ip + 3]) {

                size_t lit_len = ip - anchor;
                size_t match_len = MIN_MATCH;
                while (ip + match_len < src_len - 5 && src[ref + match_len] == src[ip + match_len]) {
                    ++match_len;
                }

                if (op >= dst_cap) return 0;
                size_t tok_pos = op++;
                uint8_t tok_lit = (lit_len >= 15) ? 15 : static_cast<uint8_t>(lit_len);
                uint8_t tok_mat = ((match_len - MIN_MATCH) >= 15) ? 15 : static_cast<uint8_t>(match_len - MIN_MATCH);
                dst[tok_pos] = static_cast<uint8_t>((tok_lit << 4) | tok_mat);

                if (lit_len >= 15 && !write_len(lit_len - 15)) return 0;
                if (op + lit_len + 2 > dst_cap) return 0;
                if (lit_len > 0) { std::memcpy(dst + op, src + anchor, lit_len); op += lit_len; }

                uint16_t offset = static_cast<uint16_t>(ip - ref);
                dst[op++] = static_cast<uint8_t>(offset & 0xFF);
                dst[op++] = static_cast<uint8_t>((offset >> 8) & 0xFF);

                if ((match_len - MIN_MATCH) >= 15 && !write_len((match_len - MIN_MATCH) - 15)) return 0;

                ip += match_len;
                anchor = ip;
            } else {
                ++ip;
            }
        }

        size_t last_lit = src_len - anchor;
        if (op >= dst_cap) return 0;
        size_t tok_pos = op++;
        uint8_t tok_lit = (last_lit >= 15) ? 15 : static_cast<uint8_t>(last_lit);
        dst[tok_pos] = static_cast<uint8_t>(tok_lit << 4);
        if (last_lit >= 15 && !write_len(last_lit - 15)) return 0;
        if (op + last_lit > dst_cap) return 0;
        if (last_lit > 0) { std::memcpy(dst + op, src + anchor, last_lit); op += last_lit; }
        return op;
    }

    static size_t decompress(const uint8_t* src, size_t src_len, uint8_t* dst, size_t dst_cap) {
        if (!src || !dst || src_len < 5) return 0;
        uint32_t orig_len = static_cast<uint32_t>(src[0])
                          | (static_cast<uint32_t>(src[1]) << 8)
                          | (static_cast<uint32_t>(src[2]) << 16)
                          | (static_cast<uint32_t>(src[3]) << 24);
        if (orig_len == 0 || orig_len > dst_cap) return 0;

        size_t ip = 4, op = 0;
        while (ip < src_len) {
            uint8_t token = src[ip++];
            size_t lit_len = token >> 4;
            if (lit_len == 15) {
                uint8_t b = 255;
                while (b == 255 && ip < src_len) { b = src[ip++]; lit_len += b; }
                if (b == 255) return 0; // truncated length
            }
            if (ip + lit_len > src_len || op + lit_len > orig_len) return 0;
            if (lit_len > 0) { std::memcpy(dst + op, src + ip, lit_len); ip += lit_len; op += lit_len; }
            if (ip >= src_len) break;

            if (ip + 2 > src_len) return 0;
            uint16_t offset = static_cast<uint16_t>(src[ip]) | (static_cast<uint16_t>(src[ip + 1]) << 8);
            ip += 2;
            if (offset == 0 || offset > op) return 0;

            size_t match_len = (token & 0x0F) + MIN_MATCH;
            if ((token & 0x0F) == 15) {
                uint8_t b = 255;
                while (b == 255 && ip < src_len) { b = src[ip++]; match_len += b; }
                if (b == 255) return 0;
            }
            if (op + match_len > orig_len) return 0;
            size_t ref = op - offset;
            for (size_t i = 0; i < match_len; ++i) dst[op++] = dst[ref + i];
        }
        return (op == orig_len) ? op : 0;
    }
};

} // namespace tr
