#include "../sudarshan_crc.h"
// Tiny Rabbit : Nano v3.1 — Board C (DevKit V1 #2: VC-02 Offline Voice + IO)
// UART2 (GPIO16 RX / 17 TX, 115200, 1k series resistors) <-> VC-02 (B7/B6)
// UART1 (GPIO25 RX / 26 TX, 921600, 1k series resistors) <-> Board B Bridge
#include <Arduino.h>
#include <cstring>
#include "../../include/tr_bus_cobs.hpp"

static constexpr int      STOP_RELAY_GPIO = 4; // Pulled LOW immediately on ROBOT_STOP
static constexpr uint32_t BUS_BAUD        = 921600;
static constexpr uint32_t VC02_BAUD       = 115200;

static HardwareSerial BusB(1);
static HardwareSerial VC02(2);
static tr::VC02Parser vc_parser;
static uint8_t        seq_num = 0;
static uint8_t        rx_buf[tr::BUS_MAX_WIRE];
static size_t         rx_len  = 0;

static void send_voice_to_cam(tr::VoiceCmdId cmd) {
    const char* q = tr::VC02Parser::cmd_to_query(cmd);
    if (!q || !*q) return;
    tr::BusPacket pkt{};
    pkt.src  = static_cast<uint8_t>(tr::NodeId::IO_C);
    pkt.dst  = static_cast<uint8_t>(tr::NodeId::CAM_A);
    pkt.type = static_cast<uint8_t>(tr::BusMsgType::VOICE_CMD);
    pkt.seq  = ++seq_num;
    size_t len = std::strlen(q);
    if (len > tr::BUS_MAX_PAYLOAD) len = tr::BUS_MAX_PAYLOAD;
    pkt.payload_len = static_cast<uint8_t>(len);
    std::memcpy(pkt.payload, q, len);

    uint8_t wire[tr::BUS_MAX_WIRE];
    size_t wlen = tr::bus_pack(pkt, wire, sizeof(wire));
    if (wlen > 0) BusB.write(wire, wlen);
}

void setup() {
    Serial.begin(115200);
    pinMode(STOP_RELAY_GPIO, OUTPUT);
    digitalWrite(STOP_RELAY_GPIO, LOW);

    BusB.begin(BUS_BAUD, SERIAL_8N1, 25, 26);
    VC02.begin(VC02_BAUD, SERIAL_8N1, 16, 17);
    Serial.println("[NODE-C] VC-02 Voice + IO Ready (115200 -> 921600 bus)");
}

void loop() {
    while (VC02.available()) {
        tr::VoiceCmdId cmd = tr::VoiceCmdId::NONE;
        if (vc_parser.feed(static_cast<uint8_t>(VC02.read()), cmd)) {
            if (cmd == tr::VoiceCmdId::ROBOT_STOP) {
                digitalWrite(STOP_RELAY_GPIO, LOW);
                Serial.println("[SAFETY] VC-02 EMERGENCY STOP TRIGGERED");
            }
            send_voice_to_cam(cmd);
        }
    }

    while (BusB.available()) {
        uint8_t b = static_cast<uint8_t>(BusB.read());
        if (rx_len < sizeof(rx_buf)) rx_buf[rx_len++] = b;
        else { rx_len = 0; continue; }
        if (b == 0x00) {
            tr::BusPacket rep{};
            if (tr::bus_unpack(rx_buf, rx_len, rep)) {
                char msg[tr::BUS_MAX_PAYLOAD + 1] = {};
                std::memcpy(msg, rep.payload, rep.payload_len);
                Serial.printf("[NODE-C REPLY seq=%u] %s\n", rep.seq, msg);
            }
            rx_len = 0;
        }
    }
}
