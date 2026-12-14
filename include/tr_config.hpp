#pragma once
#include <cstdint>
#include <cstddef>

namespace tr {

static constexpr char     OWNER_NAME[]       = "Ayush Kumar Mandal (AKM)";
static constexpr char     SYSTEM_NAME[]      = "Tiny Rabbit : Nano";
static constexpr char     SYSTEM_VERSION[]   = "v3.1-M1";
static constexpr uint32_t OWNER_LOCK_MAGIC   = 0x414B4D33u; // "AKM3"
static constexpr uint16_t CHAKRA_MAGIC       = 0x5452u;     // "TR"
static constexpr uint32_t SUPERBLOCK_MAGIC   = 0x4D455255u; // "MERU"

static constexpr size_t MAX_TEXT_BUF         = 512;
static constexpr size_t MAX_RECORD_PAYLOAD   = 4096;

enum class MemoryPlane : uint8_t {
    WORKING = 0, EPISODIC = 1, SEMANTIC = 2, PROCEDURAL = 3,
    MAG = 4, CAG = 5, RAG = 6, GRAPH = 7, AUDIT = 8, COLD = 9
};

enum class CodecFlags : uint8_t {
    RAW = 0x00, LZ4_BLOCK = 0x01, ENCRYPTED = 0x02, SUPERSEDED = 0x04
};

#pragma pack(push, 1)
struct ChakraHeader {
    uint16_t magic;
    uint8_t  zone_plane;
    uint8_t  codec_flags;
    uint32_t payload_len;
    uint32_t epoch_id;
    uint32_t parent_offset;
    uint32_t link_offset;
    uint16_t slot_1800_id;
    uint16_t salience;
    uint32_t content_hash;
    uint32_t crc32c;
};

struct MeruSuperblock {
    uint32_t magic;
    uint32_t version;
    uint32_t active_epoch;
    uint32_t record_count;
    uint32_t write_offset;
    uint32_t last_unix_time;
    uint32_t owner_lock_magic;
    uint32_t crc32c;
};
#pragma pack(pop)

static_assert(sizeof(ChakraHeader) == 32, "ChakraHeader must be 32 bytes");
static_assert(sizeof(MeruSuperblock) == 32, "MeruSuperblock must be 32 bytes");

inline uint32_t crc32c(const void* data, size_t len, uint32_t seed = 0) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t crc = ~seed;
    for (size_t i = 0; i < len; ++i) {
        crc ^= p[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc >> 1) ^ (0x82F63B78u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

inline uint32_t fnv1a_32(const void* data, size_t len) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; ++i) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}

} // namespace tr
