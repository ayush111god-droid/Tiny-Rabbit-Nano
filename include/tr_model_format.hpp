#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include "tr_config.hpp"

namespace tr {

static constexpr uint32_t TRM_MAGIC       = 0x314D5254u; // "TRM1"
static constexpr uint16_t TRM_VERSION     = 1;
static constexpr size_t   ESP32_PSRAM_CAP = 3670016u;    // 3.5 MiB safe cap

enum class QuantType : uint8_t {
    FP32        = 0,
    INT8_Q8_0   = 1,
    Q4_0        = 2,
    TERNARY_158 = 3
};

struct __attribute__((packed)) TRModelHeader {
    uint32_t magic;
    uint16_t version;
    uint8_t  quant_type;
    uint8_t  group_size;
    uint32_t dim;
    uint32_t hidden_dim;
    uint16_t n_layers;
    uint16_t n_heads;
    uint16_t n_kv_heads;
    uint16_t reserved0;
    uint32_t vocab_size;
    uint32_t seq_len;
    uint32_t weight_bytes;
    uint32_t weight_crc32c;
    uint32_t reserved[5];
    uint32_t header_crc32c;
};
static_assert(sizeof(TRModelHeader) == 64, "TRModelHeader must be 64 bytes");

inline uint32_t compute_trm_header_crc(const TRModelHeader& h) {
    return crc32c(reinterpret_cast<const uint8_t*>(&h), sizeof(TRModelHeader) - sizeof(uint32_t));
}

inline size_t estimate_kv_cache_bytes(const TRModelHeader& h) {
    if (h.n_heads == 0) return 0;
    size_t head_dim = h.dim / h.n_heads;
    size_t kv_dim   = head_dim * h.n_kv_heads;
    return static_cast<size_t>(2u) * h.n_layers * h.seq_len * kv_dim * sizeof(float);
}

inline bool validate_trm_header(const TRModelHeader& h, size_t max_ram_bytes = ESP32_PSRAM_CAP) {
    if (h.magic != TRM_MAGIC || h.version != TRM_VERSION) return false;
    if (h.quant_type > static_cast<uint8_t>(QuantType::TERNARY_158)) return false;
    if (h.dim == 0 || h.hidden_dim == 0 || h.n_layers == 0 || h.n_heads == 0 ||
        h.n_kv_heads == 0 || h.vocab_size == 0 || h.seq_len == 0 || h.weight_bytes == 0) return false;
    if ((h.dim % h.n_heads) != 0 || (h.n_heads % h.n_kv_heads) != 0) return false;
    if (h.quant_type != static_cast<uint8_t>(QuantType::FP32) &&
        (h.group_size == 0 || (h.dim % h.group_size) != 0)) return false;
    if (compute_trm_header_crc(h) != h.header_crc32c) return false;
    if (estimate_kv_cache_bytes(h) > max_ram_bytes) return false;
    return true;
}

class StreamingModelFile {
public:
    StreamingModelFile() : fp_(nullptr), valid_(false) {
        std::memset(&hdr_, 0, sizeof(hdr_));
    }
    ~StreamingModelFile() { close(); }
    StreamingModelFile(const StreamingModelFile&) = delete;
    StreamingModelFile& operator=(const StreamingModelFile&) = delete;

    void close() {
        if (fp_) { std::fclose(fp_); fp_ = nullptr; }
        valid_ = false;
    }

    bool open_and_verify(const char* path, size_t max_ram_bytes = ESP32_PSRAM_CAP) {
        close();
        if (!path || !*path) return false;
        fp_ = std::fopen(path, "rb");
        if (!fp_) return false;
        if (std::fread(&hdr_, 1, sizeof(hdr_), fp_) != sizeof(hdr_)) { close(); return false; }
        if (!validate_trm_header(hdr_, max_ram_bytes)) { close(); return false; }

        uint8_t buf[512];
        uint32_t crc = 0xFFFFFFFFu;
        uint32_t remaining = hdr_.weight_bytes;
        while (remaining > 0) {
            size_t chunk = (remaining < sizeof(buf)) ? remaining : sizeof(buf);
            if (std::fread(buf, 1, chunk, fp_) != chunk) { close(); return false; }
            for (size_t i = 0; i < chunk; ++i) {
                crc ^= buf[i];
                for (int b = 0; b < 8; ++b) crc = (crc >> 1) ^ (0x82F63B78u & (0u - (crc & 1u)));
            }
            remaining -= static_cast<uint32_t>(chunk);
        }
        if ((crc ^ 0xFFFFFFFFu) != hdr_.weight_crc32c) { close(); return false; }
        valid_ = true;
        return true;
    }

    bool is_open() const { return valid_ && fp_ != nullptr; }
    const TRModelHeader& header() const { return hdr_; }

    bool read_tensor(uint32_t weight_offset, void* dst, size_t nbytes) {
        if (!is_open() || !dst || nbytes == 0) return false;
        if (weight_offset > hdr_.weight_bytes || nbytes > hdr_.weight_bytes - weight_offset) return false;
        if (std::fseek(fp_, static_cast<long>(sizeof(TRModelHeader) + weight_offset), SEEK_SET) != 0) return false;
        return std::fread(dst, 1, nbytes, fp_) == nbytes;
    }

private:
    FILE*         fp_;
    TRModelHeader hdr_;
    bool          valid_;
};

} // namespace tr
