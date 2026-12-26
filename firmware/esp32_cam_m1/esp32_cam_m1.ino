#include "../sudarshan_crc.h"
// ============================================================================
// Tiny Rabbit : Nano v3.1 — Milestone 3 Firmware (ESP32-CAM + 64GB FAT32 SD)
// Owner Lock : Ayush Kumar Mandal (AKM)
// Hardware   : AI-Thinker ESP32-CAM (OV2640 sleep + 4MB PSRAM + 1-bit SD_MMC)
// Access     : Wi-Fi AP "TinyRabbit-AP" -> http://192.168.4.1 | Serial 115200
// ============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SD_MMC.h>
#include <FS.h>
#include <cstdlib>
#include "../../include/tr_engine.hpp"
#include "../../include/tr_webui.hpp"

static constexpr int  CAM_PWDN_GPIO = 32; // Keep OV2640 in hardware sleep 99% of the time
static constexpr char AP_SSID[]     = "TinyRabbit-AP";
static constexpr char AP_PASS[]     = "rabbit1800";

static WebServer            server(80);
static tr::TinyRabbitEngine engine;
static bool                 sd_ready = false;

static void ensure_dir(const char* path) {
    if (!SD_MMC.exists(path)) SD_MMC.mkdir(path);
}

static void json_escape(const char* in, char* out, size_t cap) {
    size_t op = 0;
    for (const char* p = in; *p && op < cap - 2; ++p) {
        if (*p == '"' || *p == '\\') { out[op++] = '\\'; out[op++] = *p; }
        else if (*p == '\n') { out[op++] = '\\'; out[op++] = 'n'; }
        else if (static_cast<unsigned char>(*p) >= 32) { out[op++] = *p; }
    }
    out[op] = '\0';
}

static bool extract_body_field(const String& body, const char* key, char* out, size_t cap) {
    String pat = String("\"") + key + "\"";
    int idx = body.indexOf(pat);
    if (idx < 0) return false;
    int col = body.indexOf(':', idx + pat.length());
    if (col < 0) return false;
    int q1 = body.indexOf('"', col + 1);
    if (q1 < 0) return false;
    int q2 = body.indexOf('"', q1 + 1);
    if (q2 < 0) return false;
    String val = body.substring(q1 + 1, q2);
    snprintf(out, cap, "%s", val.c_str());
    return val.length() > 0;
}

static void handle_root() {
    server.send(200, "text/html", tr::TR_WEBUI_HTML);
}

static void handle_ask() {
    char q[256] = {};
    if (!extract_body_field(server.arg("plain"), "query", q, sizeof(q))) {
        server.send(400, "application/json", "{\"error\":\"missing query\"}");
        return;
    }
    auto r = engine.ask(q);
    char esc_reply[640], esc_clean[320], resp[1024];
    json_escape(r.reply, esc_reply, sizeof(esc_reply));
    json_escape(r.cleaned_prompt, esc_clean, sizeof(esc_clean));
    snprintf(resp, sizeof(resp),
             "{\"gear\":%u,\"enhanced\":%s,\"abstained\":%s,\"confidence\":%.2f,\"cleaned\":\"%s\",\"reply\":\"%s\"}",
             static_cast<unsigned>(r.gear_used),
             r.prompt_enhanced ? "true" : "false",
             r.abstained ? "true" : "false",
             r.confidence, esc_clean, esc_reply);
    server.send(200, "application/json", resp);
}

static void handle_mcp() {
    char out_json[1024] = {};
    engine.handle_mcp_json(server.arg("plain").c_str(), out_json, sizeof(out_json));
    server.send(200, "application/json", out_json);
}

static void handle_time() {
    String body = server.arg("plain");
    int idx = body.indexOf("unix");
    if (idx >= 0) {
        int col = body.indexOf(':', idx);
        if (col >= 0) {
            uint32_t ts = static_cast<uint32_t>(std::strtoul(body.c_str() + col + 1, nullptr, 10));
            if (ts > 1700000000u) engine.vault().set_unix_time(ts);
        }
    }
    server.send(200, "application/json", "{\"ok\":true}");
}

static void handle_settings() {
    String body = server.arg("plain");
    int si = body.indexOf("\"style\"");
    if (si >= 0) {
        int col = body.indexOf(':', si);
        if (col >= 0) {
            int v = body.substring(col + 1).toInt();
            if (v >= 0 && v <= 2) engine.settings().style = static_cast<tr::VoiceStyle>(v);
        }
    }
    int qi = body.indexOf("\"quant\"");
    if (qi >= 0) {
        int col = body.indexOf(':', qi);
        if (col >= 0) {
            int qv = body.substring(col + 1).toInt();
            if (qv == 2 || qv == 4 || qv == 8) engine.settings().quant_bits = static_cast<uint8_t>(qv);
        }
    }
    server.send(200, "application/json", "{\"ok\":true}");
}

void setup() {
    Serial.begin(115200);
  Serial.setTimeout(TRN_SERIAL_TIMEOUT_MS);
    delay(200);

    // Keep OV2640 camera powered down by default (prevents thermal throttling & brownout)
    pinMode(CAM_PWDN_GPIO, OUTPUT);
    digitalWrite(CAM_PWDN_GPIO, HIGH);

    Serial.printf("\n[%s %s] Booting (Owner: %s)\n", tr::SYSTEM_NAME, tr::SYSTEM_VERSION, tr::OWNER_NAME);

    // Mount 64 GB FAT32 microSD in 1-bit SD_MMC mode (frees GPIO4 LED & GPIO12/13)
    if (SD_MMC.begin("/sdcard", true)) {
        sd_ready = true;
        ensure_dir("/vault");
        ensure_dir("/vault/boot_index");
        ensure_dir("/vault/smriti");
        ensure_dir("/gluttony_models");
        ensure_dir("/shilpa_genesis");
        ensure_dir("/exports");
        engine.init("/sdcard");
        Serial.printf("[CHAKRA-FS] Mounted OK (Epoch %u, %u records)\n",
                      engine.vault().active_epoch(), engine.vault().record_count());
    } else {
        Serial.println("[APAD-MODE] SD mount failed — running Reflex Core in RAM.");
    }

    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("[WEB-UI] Connect to '%s' (pass: %s) -> http://%s\n",
                  AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());

    server.on("/", HTTP_GET, handle_root);
    server.on("/api/ask", HTTP_POST, handle_ask);
    server.on("/api/time", HTTP_POST, handle_time);
    server.on("/api/settings", HTTP_POST, handle_settings);
    server.on("/mcp", HTTP_POST, handle_mcp);
    server.begin();
}

void loop() {
    server.handleClient();

    if (Serial.available()) {
        String line = Serial.readStringUntil('\n');
        line.trim();
        if (line.length() > 0) {
            auto r = engine.ask(line.c_str());
            Serial.printf("Rabbit [Gear %u] > %s\n", static_cast<unsigned>(r.gear_used), r.reply);
        }
    }
}
