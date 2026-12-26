#include "../sudarshan_crc.h"
#include <Arduino.h>
#include "SD_MMC.h"
#include "esp_camera.h"
#define PWDN_GPIO_NUM 32
static constexpr uint32_t kUartBaud = 921600;
static bool sd_ok = false;
static uint16_t crc16(const uint8_t* d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; ++i) {
    c ^= uint16_t(d[i]) << 8;
    for (int b = 0; b < 8; ++b) c = (c & 0x8000) ? uint16_t((c << 1) ^ 0x1021) : uint16_t(c << 1);
  }
  return c;
}
static void send_frame(const char* msg) {
  size_t n = strlen(msg);
  Serial.write((const uint8_t*)msg, n);
  Serial.printf("|%04X\n", crc16((const uint8_t*)msg, n));
}
void setup() {
  pinMode(PWDN_GPIO_NUM, OUTPUT); digitalWrite(PWDN_GPIO_NUM, HIGH);
  Serial.begin(kUartBaud);
  Serial.setTimeout(TRN_SERIAL_TIMEOUT_MS);
  sd_ok = SD_MMC.begin("/sdcard", true);
  send_frame(sd_ok ? "A:READY:SD1BIT" : "A:WARN:NO_SD");
}
void loop() {
  static uint32_t last_hb = 0;
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n'); cmd.trim();
    if (cmd == "PING") send_frame("A:PONG");
    else if (cmd == "STAT") {
      char buf[64];
      snprintf(buf, sizeof(buf), "A:SD=%d:PSRAM=%u", sd_ok ? 1 : 0, (unsigned)ESP.getFreePsram());
      send_frame(buf);
    }
  }
  if (millis() - last_hb >= 2000) { last_hb = millis(); send_frame("A:HB"); }
}
