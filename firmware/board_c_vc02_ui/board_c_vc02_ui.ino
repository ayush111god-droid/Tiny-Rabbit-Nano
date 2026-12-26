#include "config.h"
#include "../sudarshan_crc.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
static constexpr uint8_t kStopPin = 4;
WebServer server(80);
String last_vc02 = "none", last_a = "waiting";
void handle_root() {
  String html = "<!doctype html><html><body style='font-family:sans-serif;background:#111;color:#eee;padding:16px'>"
                "<h2>Tiny Rabbit : Nano v3.1</h2><p><b>Board A:</b> " + last_a +
                "</p><p><b>Last VC-02 Hex:</b> " + last_vc02 +
                "</p><form action='/ping'><button>Ping Board A</button></form></body></html>";
  server.send(200, "text/html", html);
}
void handle_ping() { Serial1.print("PING\n"); server.sendHeader("Location", "/"); server.send(303); }
void setup() {
  pinMode(kStopPin, INPUT_PULLUP);
  Serial.begin(115200);
  Serial.setTimeout(TRN_SERIAL_TIMEOUT_MS);
  Serial1.begin(921600, SERIAL_8N1, 26, 25);
  Serial2.begin(115200, SERIAL_8N1, 16, 17);
  WiFi.softAP(TRN_AP_SSID, TRN_AP_PASS);
  server.on("/", handle_root); server.on("/ping", handle_ping); server.begin();
  Serial.println("C:READY:AP=192.168.4.1");
}
void loop() {
  server.handleClient();
  if (digitalRead(kStopPin) == LOW) { Serial1.print("ROBOT_STOP\n"); delay(200); }
  if (Serial.available()) { last_a = Serial.readStringUntil('\n'); last_a.trim(); }
  if (Serial2.available()) {
    char hex[16]; snprintf(hex, sizeof(hex), "%02X", (uint8_t)Serial2.read());
    last_vc02 = String(hex); Serial.printf("VC02_HEX:%s\n", hex);
  }
}
