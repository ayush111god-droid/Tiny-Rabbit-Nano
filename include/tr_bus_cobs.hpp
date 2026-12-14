#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>

namespace tr {

enum class NodeId : uint8_t {
    CAM_A   = 1,
    BRAIN_B = 2,
    IO_C    = 3
};

enum class BusMsgType : uint8_t {
    PING      = 0x01,
    ACK       = 0x02,
    ASK       = 0x10,
    REPLY     = 0x11,
    VOICE_CMD = 0x20,
    TELEMETRY = 0x30
};

static constexpr size_t BUS_MAX_PAYLOAD = 240;
static constexpr size_t BUS_HDR_SIZE    = 4;
static constexpr size_t BUS_CRC_SIZE    = 2;
static constexpr size_t BUS_MAX_RAW     = BUS_HDR_SIZE + BUS_MAX_PAYLOAD + BUS_CRC_SIZE;
static constexpr size_t BUS_MAX_WIRE    = BUS_MAX_RAW + 4;

struct BusPacket {
    uint8_t src;
    uint8_t dst;
    uint8_t type;
    uint8_t seq;
    uint8_t payload_len;
    uint8_t payload[BUS_MAX_PAYLOAD];
};

inline uint16_t crc16_ccitt(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8;
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x8000u) ? static_cast<uint16_t>((crc << 1) ^ 0x1021u)
                                  : static_cast<uint16_t>(crc << 1);
        }
    }
    return crc;
}

inline size_t cobs_encode(const uint8_t* in, size_t len, uint8_t* out, size_t out_cap) {
    if (!in || !out || len == 0 || out_cap < len + 2) return 0;
    size_t read_idx = 0, write_idx = 1, code_idx = 0;
    uint8_t code = 1;
    while (read_idx < len) {
        if (write_idx >= out_cap) return 0;
        if (in[read_idx] == 0) {
            out[code_idx] = code; code = 1; code_idx = write_idx++; ++read_idx;
        } else {
            out[write_idx++] = in[read_idx++];
            if (++code == 0xFF) { out[code_idx] = code; code = 1; code_idx = write_idx++; }
        }
    }
    out[code_idx] = code;
    return write_idx;
}

inline size_t cobs_decode(const uint8_t* in, size_t len, uint8_t* out, size_t out_cap) {
    if (!in || !out || len == 0) return 0;
    size_t read_idx = 0, write_idx = 0;
    while (read_idx < len) {
        uint8_t code = in[read_idx++];
        if (code == 0) return 0;
        for (uint8_t i = 1; i < code; ++i) {
            if (read_idx >= len || write_idx >= out_cap || in[read_idx] == 0) return 0;
            out[write_idx++] = in[read_idx++];
        }
        if (code < 0xFF && read_idx < len) {
            if (write_idx >= out_cap) return 0;
            out[write_idx++] = 0;
        }
    }
    return write_idx;
}

inline size_t bus_pack(const BusPacket& pkt, uint8_t* wire_out, size_t wire_cap) {
    if (pkt.payload_len > BUS_MAX_PAYLOAD || !wire_out || wire_cap < BUS_MAX_WIRE) return 0;
    uint8_t raw[BUS_MAX_RAW];
    raw[0] = pkt.src; raw[1] = pkt.dst; raw[2] = pkt.type; raw[3] = pkt.seq;
    if (pkt.payload_len > 0) std::memcpy(raw + BUS_HDR_SIZE, pkt.payload, pkt.payload_len);
    size_t body_len = BUS_HDR_SIZE + pkt.payload_len;
    uint16_t crc = crc16_ccitt(raw, body_len);
    raw[body_len]     = static_cast<uint8_t>(crc & 0xFFu);
    raw[body_len + 1] = static_cast<uint8_t>((crc >> 8) & 0xFFu);
    size_t enc_len = cobs_encode(raw, body_len + BUS_CRC_SIZE, wire_out, wire_cap - 1);
    if (enc_len == 0) return 0;
    wire_out[enc_len] = 0x00;
    return enc_len + 1;
}

inline bool bus_unpack(const uint8_t* wire_in, size_t wire_len, BusPacket& pkt_out) {
    if (!wire_in || wire_len < 2 || wire_in[wire_len - 1] != 0x00) return false;
    uint8_t raw[BUS_MAX_RAW];
    size_t raw_len = cobs_decode(wire_in, wire_len - 1, raw, sizeof(raw));
    if (raw_len < BUS_HDR_SIZE + BUS_CRC_SIZE || raw_len > BUS_MAX_RAW) return false;
    size_t body_len = raw_len - BUS_CRC_SIZE;
    uint16_t expected = static_cast<uint16_t>(raw[body_len]) |
                        (static_cast<uint16_t>(raw[body_len + 1]) << 8);
    if (crc16_ccitt(raw, body_len) != expected) return false;
    pkt_out.src = raw[0]; pkt_out.dst = raw[1]; pkt_out.type = raw[2]; pkt_out.seq = raw[3];
    pkt_out.payload_len = static_cast<uint8_t>(body_len - BUS_HDR_SIZE);
    if (pkt_out.payload_len > 0) std::memcpy(pkt_out.payload, raw + BUS_HDR_SIZE, pkt_out.payload_len);
    return true;
}

enum class VoiceCmdId : uint8_t {
    NONE = 0x00, WAKE = 0x01, SYS_STATUS = 0x02,
    ROLLBACK = 0x03, CAM_SNAP = 0x04, SLEEP_ECO = 0x05, ROBOT_STOP = 0xFF
};

class VC02Parser {
public:
    VC02Parser() : state_(0), cmd_(0) {}
    void reset() { state_ = 0; cmd_ = 0; }

    bool feed(uint8_t b, VoiceCmdId& out_cmd) {
        switch (state_) {
            case 0: if (b == 0xAAu) state_ = 1; return false;
            case 1: state_ = (b == 0x55u) ? 2 : (b == 0xAAu ? 1 : 0); return false;
            case 2: cmd_ = b; state_ = 3; return false;
            case 3:
                state_ = 0;
                if (b == static_cast<uint8_t>(cmd_ ^ 0x5Au) && cmd_ != 0x00u) {
                    out_cmd = static_cast<VoiceCmdId>(cmd_);
                    return true;
                }
                return false;
            default: state_ = 0; return false;
        }
    }

    static const char* cmd_to_query(VoiceCmdId id) {
        switch (id) {
            case VoiceCmdId::WAKE:       return "who is your owner";
            case VoiceCmdId::SYS_STATUS: return "sys.status";
            case VoiceCmdId::ROLLBACK:   return "memory.rollback";
            case VoiceCmdId::CAM_SNAP:   return "camera snapshot";
            case VoiceCmdId::SLEEP_ECO:  return "sleep eco mode";
            case VoiceCmdId::ROBOT_STOP: return "EMERGENCY STOP";
            default:                     return "";
        }
    }
private:
    uint8_t state_;
    uint8_t cmd_;
};

} // namespace tr
