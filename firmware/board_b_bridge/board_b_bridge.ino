#include "../sudarshan_crc.h"
#include <Arduino.h>
#include <WiFi.h>
#include "esp_bt.h"
static constexpr uint32_t kUartBaud = 921600;
void setup() {
  WiFi.mode(WIFI_OFF); btStop(); esp_bt_controller_disable();
  Serial.begin(115200);
  Serial1.begin(kUartBaud, SERIAL_8N1, 26, 25);
  Serial2.begin(kUartBaud, SERIAL_8N1, 16, 17);
  Serial.println("B:READY:AIRGAP_921600");
}
void loop() {
  while (Serial1.available()) Serial2.write(Serial1.read());
  while (Serial2.available()) Serial1.write(Serial2.read());
}
