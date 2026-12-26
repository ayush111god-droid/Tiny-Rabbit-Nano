#pragma once
// SUDARSHAN CHAKRA Hardware Link Integrity (CRC-16/CCITT-FALSE + 50ms UART timeout)
#include <stdint.h>
#include <stddef.h>
#define TRN_SERIAL_TIMEOUT_MS 50

static inline uint16_t trn_crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int b = 0; b < 8; b++) {
            crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) : (crc << 1);
        }
    }
    return crc;
}
