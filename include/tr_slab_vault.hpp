#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <cctype>
#include "tr_config.hpp"
#include "tr_lz4.hpp"
#include "tr_hdc.hpp"

namespace tr {

class SlabVault {
public:
    static constexpr size_t MAX_VAULT_INDEX     = 256;
    static constexpr size_t MAX_CURIOSITY_ITEMS = 64;

    struct IndexEntry {
        uint32_t offset;
        uint32_t epoch_id;
        uint32_t key_hash;
        uint32_t content_hash;
        uint16_t slot_1800_id;
        uint8_t  plane;
        uint8_t  flags;
        char     key[48];
        HDCVector vec;
    };

    struct QueryResult {
        bool     found;
        float    confidence;
        uint32_t offset;
        uint32_t epoch_id;
        char     key[48];
        char     value[MAX_TEXT_BUF];
    };

    SlabVault() { reset_memory(); }

    void reset_memory() {
        std::memset(&sb_, 0, sizeof(sb_));
        sb_.magic            = SUPERBLOCK_MAGIC;
        sb_.version          = 301;
        sb_.active_epoch     = 1;
        sb_.owner_lock_magic = OWNER_LOCK_MAGIC;
        index_count_         = 0;
        curiosity_count_     = 0;
        mag_key_             = 0xA57E19C3u;
        root_dir_[0]         = '\0';
        std::memset(index_, 0, sizeof(index_));
        std::memset(curiosity_, 0, sizeof(curiosity_));
    }

    bool mount(const char* root_dir) {
        if (!root_dir || !*root_dir) return false;
        std::snprintf(root_dir_, sizeof(root_dir_), "%.191s", root_dir);
        load_superblock();
        rebuild_index_from_slab();
        return true;
    }

    void set_mag_pin(const char* pin) {
        if (pin && *pin) mag_key_ = fnv1a_32(pin, std::strlen(pin)) ^ 0xA57E19C3u;
    }

    uint32_t active_epoch() const { return sb_.active_epoch; }
    uint32_t record_count() const { return static_cast<uint32_t>(index_count_); }
    uint32_t write_offset() const { return sb_.write_offset; }
    size_t   curiosity_count() const { return curiosity_count_; }
    uint32_t last_unix_time() const { return sb_.last_unix_time; }

    void set_unix_time(uint32_t ts) { sb_.last_unix_time = ts; save_superblock(); }
    uint32_t begin_epoch() { sb_.active_epoch += 1; save_superblock(); return sb_.active_epoch; }

    bool rollback_epoch() {
        if (sb_.active_epoch <= 1) return false;
        sb_.active_epoch -= 1;
        save_superblock();
        rebuild_index_from_slab();
        return true;
    }

    bool log_curiosity(const char* query) {
        if (!query || !*query || curiosity_count_ >= MAX_CURIOSITY_ITEMS) return false;
        for (size_t i = 0; i < curiosity_count_; ++i) {
            if (std::strcmp(curiosity_[i], query) == 0) return true;
        }
        std::snprintf(curiosity_[curiosity_count_++], 128, "%.127s", query);
        if (root_dir_[0]) {
            char path[256];
            std::snprintf(path, sizeof(path), "%.190s/vault/boot_index/curiosity_queue.txt", root_dir_);
            if (FILE* f = std::fopen(path, "ab")) {
                std::fprintf(f, "%u|%s\n", sb_.last_unix_time, query);
                std::fclose(f);
            }
        }
        return true;
    }

    bool put(const char* key, const char* value, MemoryPlane plane = MemoryPlane::SEMANTIC,
             uint16_t slot_1800 = 1, bool* out_conflict = nullptr, char* out_old = nullptr, size_t out_old_cap = 0) {
        if (!key || !value || !*key || !*value || index_count_ >= MAX_VAULT_INDEX) return false;

        char norm_key[48];
        normalize_key(key, norm_key, sizeof(norm_key));
        uint32_t khash = fnv1a_32(norm_key, std::strlen(norm_key));
        uint32_t chash = fnv1a_32(value, std::strlen(value));

        uint32_t link_off = 0;
        for (size_t i = index_count_; i > 0; --i) {
            const auto& e = index_[i - 1];
            if (e.epoch_id > sb_.active_epoch) continue;
            if (e.key_hash == khash && std::strcmp(e.key, norm_key) == 0) {
                if (e.content_hash == chash) {
                    if (out_conflict) *out_conflict = false;
                    return true; // dedup
                }
                link_off = e.offset;
                if (out_conflict) *out_conflict = true;
                if (out_old && out_old_cap > 0) read_payload_at(e.offset, out_old, out_old_cap);
                break;
            }
        }

        static uint8_t plain_buf[MAX_RECORD_PAYLOAD];
        static uint8_t comp_buf[MAX_RECORD_PAYLOAD + 64];
        static uint8_t final_buf[MAX_RECORD_PAYLOAD + 64];

        int plen = std::snprintf(reinterpret_cast<char*>(plain_buf), sizeof(plain_buf), "%s\n%s", norm_key, value);
        if (plen <= 0 || static_cast<size_t>(plen) >= sizeof(plain_buf)) return false;

        uint8_t flags = static_cast<uint8_t>(CodecFlags::RAW);
        const uint8_t* store_ptr = plain_buf;
        size_t store_len = static_cast<size_t>(plen);

        size_t clen = TinyLZ4::compress(plain_buf, store_len, comp_buf, sizeof(comp_buf));
        if (clen > 0 && clen < store_len) {
            store_ptr = comp_buf;
            store_len = clen;
            flags |= static_cast<uint8_t>(CodecFlags::LZ4_BLOCK);
        }

        std::memcpy(final_buf, store_ptr, store_len);
        if (plane == MemoryPlane::MAG) {
            ctr_crypt(final_buf, store_len, mag_key_, sb_.write_offset);
            flags |= static_cast<uint8_t>(CodecFlags::ENCRYPTED);
        }

        ChakraHeader hdr{};
        hdr.magic        = CHAKRA_MAGIC;
        hdr.zone_plane   = static_cast<uint8_t>(plane);
        hdr.codec_flags  = flags;
        hdr.payload_len  = static_cast<uint32_t>(store_len);
        hdr.epoch_id     = sb_.active_epoch;
        hdr.link_offset  = link_off;
        hdr.slot_1800_id = slot_1800;
        hdr.salience     = 1000;
        hdr.content_hash = chash;
        uint32_t c       = crc32c(&hdr, sizeof(ChakraHeader) - 4, 0);
        hdr.crc32c       = crc32c(final_buf, store_len, c);

        uint32_t write_pos = sb_.write_offset;
        if (root_dir_[0]) {
            char path[256];
            std::snprintf(path, sizeof(path), "%.190s/vault/smriti/slab_00.bin", root_dir_);
            FILE* f = std::fopen(path, "r+b");
            if (!f) f = std::fopen(path, "wb");
            if (!f) return false;
            std::fseek(f, static_cast<long>(write_pos), SEEK_SET);
            std::fwrite(&hdr, 1, sizeof(hdr), f);
            std::fwrite(final_buf, 1, store_len, f);
            std::fflush(f);
            std::fclose(f);
        }

        sb_.write_offset += static_cast<uint32_t>(sizeof(hdr) + store_len);
        sb_.record_count += 1;

        IndexEntry& ie  = index_[index_count_++];
        ie.offset       = write_pos;
        ie.epoch_id     = hdr.epoch_id;
        ie.key_hash     = khash;
        ie.content_hash = chash;
        ie.slot_1800_id = slot_1800;
        ie.plane        = hdr.zone_plane;
        ie.flags        = hdr.codec_flags;
        std::snprintf(ie.key, sizeof(ie.key), "%.47s", norm_key);

        char combined[192];
        std::snprintf(combined, sizeof(combined), "%.47s %.140s", norm_key, value);
        ie.vec = HDCVector::encode_text(combined);
        save_superblock();
        return true;
    }

    QueryResult search(const char* query) {
        QueryResult res{};
        if (!query || !*query || index_count_ == 0) return res;

        char qnorm[128];
        normalize_key(query, qnorm, sizeof(qnorm));
        HDCVector qvec = HDCVector::encode_text(qnorm);

        float best_score = 0.0f;
        int best_idx = -1;

        for (size_t i = 0; i < index_count_; ++i) {
            const auto& e = index_[i];
            if (e.epoch_id > sb_.active_epoch) continue;

            float hdc_sim = qvec.similarity(e.vec);
            float lex = 0.0f;
            if (std::strcmp(qnorm, e.key) == 0) lex = 1.0f;
            else if (std::strstr(qnorm, e.key) || std::strstr(e.key, qnorm)) lex = 0.85f;
            else {
                size_t hits = count_word_hits(qnorm, e.key);
                if (hits > 0) lex = (0.45f + 0.15f * static_cast<float>(hits) > 0.80f) ? 0.80f : (0.45f + 0.15f * static_cast<float>(hits));
            }

            float score = (lex == 1.0f)
                ? (1.0f + 0.001f * static_cast<float>(e.epoch_id))
                : ((lex > 0.0f) ? (0.65f * lex + 0.35f * hdc_sim)
                                : (hdc_sim > 0.54f ? (hdc_sim - 0.50f) * 4.0f : 0.0f));
            if (score > best_score || (score == best_score && score > 0.0f && static_cast<int>(i) > best_idx)) {
                best_score = score;
                best_idx = static_cast<int>(i);
            }
        }

        if (best_idx < 0 || best_score < 0.42f) return res;
        const auto& w = index_[best_idx];
        char val[MAX_TEXT_BUF];
        if (!read_payload_at(w.offset, val, sizeof(val))) return res;

        res.found      = true;
        res.confidence = (best_score > 1.0f) ? 1.0f : best_score;
        res.offset     = w.offset;
        res.epoch_id   = w.epoch_id;
        std::snprintf(res.key, sizeof(res.key), "%.47s", w.key);
        std::snprintf(res.value, sizeof(res.value), "%.511s", val);
        return res;
    }

private:
    MeruSuperblock sb_;
    char           root_dir_[192];
    uint32_t       mag_key_;
    IndexEntry     index_[MAX_VAULT_INDEX];
    size_t         index_count_;
    char           curiosity_[MAX_CURIOSITY_ITEMS][128];
    size_t         curiosity_count_;

    static void normalize_key(const char* in, char* out, size_t cap) {
        size_t op = 0;
        for (const char* p = in; *p && op < cap - 1; ++p) {
            unsigned char c = static_cast<unsigned char>(*p);
            if (std::isalnum(c)) out[op++] = static_cast<char>(std::tolower(c));
            else if ((std::isspace(c) || c == '-' || c == '_') && op > 0 && out[op - 1] != ' ') out[op++] = ' ';
        }
        while (op > 0 && out[op - 1] == ' ') --op;
        out[op] = '\0';
    }

    static size_t count_word_hits(const char* a, const char* b) {
        size_t hits = 0;
        const char* p = b;
        while (*p) {
            while (*p == ' ') ++p;
            const char* s = p;
            while (*p && *p != ' ') ++p;
            size_t len = static_cast<size_t>(p - s);
            if (len >= 3) {
                char tok[48];
                if (len >= sizeof(tok)) len = sizeof(tok) - 1;
                std::memcpy(tok, s, len); tok[len] = '\0';
                if (std::strstr(a, tok)) ++hits;
            }
        }
        return hits;
    }

    static void ctr_crypt(uint8_t* buf, size_t len, uint32_t key, uint32_t nonce) {
        uint64_t st = (static_cast<uint64_t>(key) << 32) ^ nonce ^ 0x9E3779B97F4A7C15ULL;
        for (size_t i = 0; i < len; ++i) {
            if ((i & 7u) == 0) st = HDCVector::splitmix64(st);
            buf[i] ^= static_cast<uint8_t>((st >> ((i & 7u) * 8)) & 0xFFu);
        }
    }

    bool read_payload_at(uint32_t offset, char* out_val, size_t out_cap) {
        if (!root_dir_[0] || !out_val || out_cap == 0) return false;
        char path[256];
        std::snprintf(path, sizeof(path), "%.190s/vault/smriti/slab_00.bin", root_dir_);
        FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        if (std::fseek(f, static_cast<long>(offset), SEEK_SET) != 0) { std::fclose(f); return false; }

        ChakraHeader hdr{};
        if (std::fread(&hdr, 1, sizeof(hdr), f) != sizeof(hdr) || hdr.magic != CHAKRA_MAGIC || hdr.payload_len > MAX_RECORD_PAYLOAD) {
            std::fclose(f); return false;
        }
        static uint8_t raw_buf[MAX_RECORD_PAYLOAD + 64];
        static uint8_t dec_buf[MAX_RECORD_PAYLOAD + 64];
        if (std::fread(raw_buf, 1, hdr.payload_len, f) != hdr.payload_len) { std::fclose(f); return false; }
        std::fclose(f);

        ChakraHeader chk = hdr; chk.crc32c = 0;
        uint32_t c = crc32c(raw_buf, hdr.payload_len, crc32c(&chk, sizeof(ChakraHeader) - 4, 0));
        if (c != hdr.crc32c) return false;

        if (hdr.codec_flags & static_cast<uint8_t>(CodecFlags::ENCRYPTED)) {
            ctr_crypt(raw_buf, hdr.payload_len, mag_key_, offset);
        }
        const uint8_t* ptr = raw_buf;
        size_t len = hdr.payload_len;
        if (hdr.codec_flags & static_cast<uint8_t>(CodecFlags::LZ4_BLOCK)) {
            len = TinyLZ4::decompress(raw_buf, hdr.payload_len, dec_buf, sizeof(dec_buf) - 1);
            if (len == 0) return false;
            ptr = dec_buf;
        }
        const char* txt = reinterpret_cast<const char*>(ptr);
        const char* nl = static_cast<const char*>(std::memchr(txt, '\n', len));
        if (!nl) return false;
        size_t vlen = len - static_cast<size_t>((nl + 1) - txt);
        if (vlen >= out_cap) vlen = out_cap - 1;
        std::memcpy(out_val, nl + 1, vlen);
        out_val[vlen] = '\0';
        return fnv1a_32(out_val, vlen) == hdr.content_hash;
    }

    void save_superblock() {
        if (!root_dir_[0]) return;
        sb_.crc32c = 0;
        sb_.crc32c = crc32c(&sb_, sizeof(sb_) - 4, 0);
        const char* names[2] = {"superblock_a.bin", "superblock_b.bin"};
        for (int i = 0; i < 2; ++i) {
            char path[256];
            std::snprintf(path, sizeof(path), "%.190s/vault/boot_index/%s", root_dir_, names[i]);
            if (FILE* f = std::fopen(path, "wb")) {
                std::fwrite(&sb_, 1, sizeof(sb_), f);
                std::fflush(f);
                std::fclose(f);
            }
        }
    }

    void load_superblock() {
        const char* names[2] = {"superblock_a.bin", "superblock_b.bin"};
        MeruSuperblock best{};
        bool found = false;
        for (int i = 0; i < 2; ++i) {
            char path[256];
            std::snprintf(path, sizeof(path), "%.190s/vault/boot_index/%s", root_dir_, names[i]);
            if (FILE* f = std::fopen(path, "rb")) {
                MeruSuperblock tmp{};
                if (std::fread(&tmp, 1, sizeof(tmp), f) == sizeof(tmp) && tmp.magic == SUPERBLOCK_MAGIC) {
                    uint32_t saved = tmp.crc32c; tmp.crc32c = 0;
                    if (crc32c(&tmp, sizeof(tmp) - 4, 0) == saved) {
                        tmp.crc32c = saved;
                        if (!found || tmp.active_epoch >= best.active_epoch) { best = tmp; found = true; }
                    }
                }
                std::fclose(f);
            }
        }
        if (found) sb_ = best; else save_superblock();
    }

    void rebuild_index_from_slab() {
        index_count_ = 0;
        if (!root_dir_[0]) return;
        char path[256];
        std::snprintf(path, sizeof(path), "%.190s/vault/smriti/slab_00.bin", root_dir_);
        FILE* f = std::fopen(path, "rb");
        if (!f) return;

        uint32_t pos = 0;
        static uint8_t raw_buf[MAX_RECORD_PAYLOAD + 64];
        static uint8_t dec_buf[MAX_RECORD_PAYLOAD + 64];

        while (index_count_ < MAX_VAULT_INDEX) {
            ChakraHeader hdr{};
            if (std::fread(&hdr, 1, sizeof(hdr), f) != sizeof(hdr)) break;
            if (hdr.magic != CHAKRA_MAGIC || hdr.payload_len > MAX_RECORD_PAYLOAD) break;
            if (std::fread(raw_buf, 1, hdr.payload_len, f) != hdr.payload_len) break;

            if (hdr.epoch_id <= sb_.active_epoch) {
                ChakraHeader chk = hdr; chk.crc32c = 0;
                uint32_t c = crc32c(raw_buf, hdr.payload_len, crc32c(&chk, sizeof(ChakraHeader) - 4, 0));
                if (c == hdr.crc32c) {
                    if (hdr.codec_flags & static_cast<uint8_t>(CodecFlags::ENCRYPTED)) {
                        ctr_crypt(raw_buf, hdr.payload_len, mag_key_, pos);
                    }
                    const uint8_t* ptr = raw_buf;
                    size_t len = hdr.payload_len;
                    if (hdr.codec_flags & static_cast<uint8_t>(CodecFlags::LZ4_BLOCK)) {
                        len = TinyLZ4::decompress(raw_buf, hdr.payload_len, dec_buf, sizeof(dec_buf) - 1);
                        ptr = dec_buf;
                    }
                    if (len > 0) {
                        const char* txt = reinterpret_cast<const char*>(ptr);
                        const char* nl = static_cast<const char*>(std::memchr(txt, '\n', len));
                        if (nl) {
                            size_t vlen = len - static_cast<size_t>((nl + 1) - txt);
                            if (fnv1a_32(nl + 1, vlen) == hdr.content_hash) {
                                size_t klen = static_cast<size_t>(nl - txt);
                                if (klen >= 47) klen = 47;
                                IndexEntry& ie  = index_[index_count_++];
                                ie.offset       = pos;
                                ie.epoch_id     = hdr.epoch_id;
                                ie.content_hash = hdr.content_hash;
                                ie.slot_1800_id = hdr.slot_1800_id;
                                ie.plane        = hdr.zone_plane;
                                ie.flags        = hdr.codec_flags;
                                std::memcpy(ie.key, txt, klen); ie.key[klen] = '\0';
                                ie.key_hash = fnv1a_32(ie.key, klen);
char combined[192];
                                std::snprintf(combined, sizeof(combined), "%.47s %.*s", ie.key,
                                              static_cast<int>(vlen > 120 ? 120 : vlen), nl + 1);
                                ie.vec = HDCVector::encode_text(combined);
                            }
                        }
                    }
                }
            }
            pos += static_cast<uint32_t>(sizeof(hdr) + hdr.payload_len);
        }
        if (pos > sb_.write_offset) sb_.write_offset = pos;
        std::fclose(f);
    }
};

} // namespace tr
