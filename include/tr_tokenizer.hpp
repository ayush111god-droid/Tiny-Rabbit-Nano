#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include "tr_config.hpp"

namespace tr {

static constexpr uint16_t TOK_BOS        = 0;
static constexpr uint16_t TOK_EOS        = 1;
static constexpr uint16_t TOK_UNK        = 2;
static constexpr uint16_t TOK_PAD        = 3;
static constexpr uint16_t TOK_BYTE_BASE  = 4;
static constexpr uint16_t TOK_MERGE_BASE = 260;
static constexpr size_t   TOK_MAX_MERGES = 252;
static constexpr size_t   TOK_MAX_VOCAB  = TOK_MERGE_BASE + TOK_MAX_MERGES;
static constexpr size_t   TOK_MAX_LEN    = 32;
static constexpr uint32_t TRK_MAGIC      = 0x314B5254u; // "TRK1"

struct MergeRule {
    uint16_t left;
    uint16_t right;
    uint16_t merged_id;
    int16_t  score;
};

class ByteBPETokenizer {
public:
    ByteBPETokenizer() { reset(); }

    void reset() {
        merge_count_ = 0;
        std::memset(merges_, 0, sizeof(merges_));
        std::memset(piece_len_, 0, sizeof(piece_len_));
        std::memset(pieces_, 0, sizeof(pieces_));
        for (uint16_t b = 0; b < 256; ++b) {
            uint16_t id = static_cast<uint16_t>(TOK_BYTE_BASE + b);
            pieces_[id][0] = static_cast<uint8_t>(b);
            piece_len_[id] = 1;
        }
    }

    uint16_t vocab_size() const { return static_cast<uint16_t>(TOK_MERGE_BASE + merge_count_); }
    size_t   merge_count() const { return merge_count_; }

    uint16_t add_merge(uint16_t left, uint16_t right, int16_t score) {
        if (merge_count_ >= TOK_MAX_MERGES) return 0;
        uint16_t cur_vocab = vocab_size();
        if (left < TOK_BYTE_BASE || right < TOK_BYTE_BASE || left >= cur_vocab || right >= cur_vocab) return 0;
        size_t l1 = piece_len_[left], l2 = piece_len_[right];
        if (l1 == 0 || l2 == 0 || l1 + l2 > TOK_MAX_LEN) return 0;
        uint16_t nid = cur_vocab;
        merges_[merge_count_++] = {left, right, nid, score};
        std::memcpy(pieces_[nid], pieces_[left], l1);
        std::memcpy(pieces_[nid] + l1, pieces_[right], l2);
        piece_len_[nid] = static_cast<uint8_t>(l1 + l2);
        return nid;
    }

    size_t encode(const char* text, uint16_t* out_ids, size_t max_out, bool add_bos = false, bool add_eos = false) const {
        if (!out_ids || max_out == 0) return 0;
        size_t n = 0;
        if (add_bos && n < max_out) out_ids[n++] = TOK_BOS;
        if (text) {
            size_t reserve_eos = add_eos ? 1u : 0u;
            for (const uint8_t* p = reinterpret_cast<const uint8_t*>(text); *p && n + reserve_eos < max_out; ++p)
                out_ids[n++] = static_cast<uint16_t>(TOK_BYTE_BASE + *p);
        }
        size_t start = add_bos ? 1u : 0u;
        while (n > start + 1 && merge_count_ > 0) {
            int best_score = -32769;
            size_t best_pos = 0;
            uint16_t best_id = 0;
            for (size_t i = start; i + 1 < n; ++i) {
                for (size_t m = 0; m < merge_count_; ++m) {
                    if (merges_[m].left == out_ids[i] && merges_[m].right == out_ids[i + 1]) {
                        if (merges_[m].score > best_score) {
                            best_score = merges_[m].score; best_pos = i; best_id = merges_[m].merged_id;
                        }
                        break;
                    }
                }
            }
            if (best_id == 0) break;
            out_ids[best_pos] = best_id;
            for (size_t j = best_pos + 1; j + 1 < n; ++j) out_ids[j] = out_ids[j + 1];
            --n;
        }
        if (add_eos && n < max_out) out_ids[n++] = TOK_EOS;
        return n;
    }

    size_t decode(const uint16_t* ids, size_t count, char* out_buf, size_t out_cap) const {
        if (!out_buf || out_cap == 0) return 0;
        size_t op = 0;
        uint16_t cur_vocab = vocab_size();
        for (size_t i = 0; i < count && ids; ++i) {
            uint16_t id = ids[i];
            if (id < TOK_BYTE_BASE || id >= cur_vocab) continue;
            uint8_t plen = piece_len_[id];
            if (op + plen >= out_cap) break;
            std::memcpy(out_buf + op, pieces_[id], plen);
            op += plen;
        }
        out_buf[op] = '\0';
        return op;
    }

    bool save_bin(const char* path) const {
        if (!path || !*path) return false;
        FILE* f = std::fopen(path, "wb");
        if (!f) return false;
        uint32_t magic = TRK_MAGIC;
        uint16_t cnt = static_cast<uint16_t>(merge_count_);
        uint32_t crc = (cnt > 0) ? crc32c(reinterpret_cast<const uint8_t*>(merges_), cnt * sizeof(MergeRule)) : 0u;
        std::fwrite(&magic, 1, sizeof(magic), f);
        std::fwrite(&cnt, 1, sizeof(cnt), f);
        std::fwrite(&crc, 1, sizeof(crc), f);
        if (cnt > 0) std::fwrite(merges_, sizeof(MergeRule), cnt, f);
        std::fclose(f);
        return true;
    }

    bool load_bin(const char* path) {
        reset();
        if (!path || !*path) return false;
        FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        uint32_t magic = 0, crc = 0; uint16_t cnt = 0;
        bool ok = (std::fread(&magic, 1, sizeof(magic), f) == sizeof(magic)) &&
                  (std::fread(&cnt, 1, sizeof(cnt), f) == sizeof(cnt)) &&
                  (std::fread(&crc, 1, sizeof(crc), f) == sizeof(crc)) &&
                  (magic == TRK_MAGIC) && (cnt <= TOK_MAX_MERGES);
        MergeRule tmp[TOK_MAX_MERGES];
        if (ok && cnt > 0) {
            ok = (std::fread(tmp, sizeof(MergeRule), cnt, f) == cnt) &&
                 (crc32c(reinterpret_cast<const uint8_t*>(tmp), cnt * sizeof(MergeRule)) == crc);
        }
        std::fclose(f);
        if (!ok) { reset(); return false; }
        for (uint16_t i = 0; i < cnt; ++i) {
            if (add_merge(tmp[i].left, tmp[i].right, tmp[i].score) != tmp[i].merged_id) { reset(); return false; }
        }
        return true;
    }

private:
    MergeRule merges_[TOK_MAX_MERGES];
    size_t    merge_count_;
    uint8_t   pieces_[TOK_MAX_VOCAB][TOK_MAX_LEN];
    uint8_t   piece_len_[TOK_MAX_VOCAB];
};

} // namespace tr
