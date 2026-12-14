#include <cstdio>
#include <cstring>
#include "../include/tr_bus_cobs.hpp"

static int pass_cnt = 0;
static int fail_cnt = 0;

static void check(bool cond, const char* label) {
    if (cond) { ++pass_cnt; }
    else { ++fail_cnt; std::printf("[FAIL] %s\n", label); }
}

int main() {
    tr::BusPacket tx{};
    tx.src  = static_cast<uint8_t>(tr::NodeId::IO_C);
    tx.dst  = static_cast<uint8_t>(tr::NodeId::CAM_A);
    tx.type = static_cast<uint8_t>(tr::BusMsgType::ASK);
    tx.seq  = 7;
    const uint8_t data[] = {0x00, 'H', 'i', 0x00, 0x00, '!', 0x00};
    tx.payload_len = sizeof(data);
    std::memcpy(tx.payload, data, sizeof(data));

    uint8_t wire[tr::BUS_MAX_WIRE] = {};
    size_t wlen = tr::bus_pack(tx, wire, sizeof(wire));
    check(wlen > 0 && wire[wlen - 1] == 0x00, "01. bus_pack produces 0x00-terminated wire frame");

    bool zero_inside = false;
    for (size_t i = 0; i + 1 < wlen; ++i) if (wire[i] == 0x00) zero_inside = true;
    check(!zero_inside, "02. COBS removes all interior 0x00 bytes");

    tr::BusPacket rx{};
    check(tr::bus_unpack(wire, wlen, rx), "03. bus_unpack decodes valid frame");
    check(rx.src == tx.src && rx.dst == tx.dst && rx.type == tx.type && rx.seq == 7 &&
          rx.payload_len == sizeof(data) && std::memcmp(rx.payload, data, sizeof(data)) == 0,
          "04. Payload with embedded 0x00 bytes round-trips identically");

    tr::BusPacket ping{};
    ping.src = static_cast<uint8_t>(tr::NodeId::BRAIN_B);
    ping.dst = static_cast<uint8_t>(tr::NodeId::CAM_A);
    ping.type = static_cast<uint8_t>(tr::BusMsgType::PING);
    ping.seq = 1;
    ping.payload_len = 0;
    size_t plen = tr::bus_pack(ping, wire, sizeof(wire));
    tr::BusPacket ping_rx{};
    check(plen > 0 && tr::bus_unpack(wire, plen, ping_rx) && ping_rx.payload_len == 0,
          "05. Zero-payload PING packet round-trips");

    size_t flen = tr::bus_pack(tx, wire, sizeof(wire));
    wire[2] ^= 0x01;
    check(!tr::bus_unpack(wire, flen, rx), "06. Adversarial: 1-bit wire flip rejected by CRC-16");

    flen = tr::bus_pack(tx, wire, sizeof(wire));
    check(!tr::bus_unpack(wire, flen - 1, rx), "07. Adversarial: Missing 0x00 delimiter rejected");
    check(!tr::bus_unpack(wire, 3, rx), "08. Adversarial: Truncated frame rejected");

    tr::BusPacket big{};
    big.payload_len = 250;
    check(tr::bus_pack(big, wire, sizeof(wire)) == 0, "09. Adversarial: Oversized payload (>240B) rejected");

    tr::VC02Parser vc;
    tr::VoiceCmdId cmd = tr::VoiceCmdId::NONE;
    const uint8_t noisy_stream[] = {0x12, 0xAA, 0xAA, 0x55, 0x03, static_cast<uint8_t>(0x03 ^ 0x5A)};
    bool got = false;
    for (uint8_t b : noisy_stream) {
        if (vc.feed(b, cmd)) got = true;
    }
    check(got && cmd == tr::VoiceCmdId::ROLLBACK, "10. VC-02 resyncs past noise & decodes ROLLBACK (0x03)");
    check(std::strcmp(tr::VC02Parser::cmd_to_query(cmd), "memory.rollback") == 0,
          "11. VC-02 maps ROLLBACK slot to memory.rollback");

    const uint8_t bad_vc[] = {0xAA, 0x55, 0xFF, 0x00};
    got = false;
    for (uint8_t b : bad_vc) {
        if (vc.feed(b, cmd)) got = true;
    }
    check(!got, "12. Adversarial: Corrupted VC-02 XOR checksum rejected");

    std::printf("MILESTONE 4A (BUS+VC02) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
