#include "../sudarshan_crc.h"
// Tiny Rabbit : Nano v3.1 — Board B (DevKit V1 #1: Wi-Fi OFF Cluster Bridge)
// UART1 (GPIO16 RX / 17 TX, 921600, 1k series resistors) <-> Board A (ESP32-CAM)
// UART2 (GPIO25 RX / 26 TX, 921600, 1k series resistors) <-> Board C (VC-02 / IO)
#include <Arduino.h>
#include <WiFi.h>
#include "../../include/tr_bus_cobs.hpp"

static constexpr uint32_t BUS_BAUD = 921600;
static HardwareSerial BusA(1);
static HardwareSerial BusC(2);

struct RxBuf {
    uint8_t buf[tr::BUS_MAX_WIRE];
    size_t  len = 0;
};
static RxBuf rxA, rxC;

static void forward_if_valid(HardwareSerial& in_port, HardwareSerial& out_port, RxBuf& rb) {
    while (in_port.available()) {
        uint8_t b = static_cast<uint8_t>(in_port.read());
        if (rb.len < sizeof(rb.buf)) rb.buf[rb.len++] = b;
        else { rb.len = 0; continue; }
        if (b == 0x00) {
            tr::BusPacket pkt{};
            if (tr::bus_unpack(rb.buf, rb.len, pkt)) {
                out_port.write(rb.buf, rb.len);
            }
            rb.len = 0;
        }
    }
}

void setup() {
    Serial.begin(115200);
    // Permanently disable Wi-Fi & Bluetooth to free +110 KB SRAM & cut RF noise
    WiFi.mode(WIFI_OFF);
    btStop();

    BusA.begin(BUS_BAUD, SERIAL_8N1, 16, 17);
    BusC.begin(BUS_BAUD, SERIAL_8N1, 25, 26);
    Serial.println("[NODE-B] Wi-Fi OFF Bridge Ready (921600 COBS+CRC16)");
}

void loop() {
    forward_if_valid(BusC, BusA, rxC);
    forward_if_valid(BusA, BusC, rxA);
}
