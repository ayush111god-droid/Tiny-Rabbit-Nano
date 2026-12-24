#pragma once
#include <cstdint>
#include "hw01_board_a_esp32cam.hpp"
namespace tr::hw {
// Phase 106 (HW-02): Board B (ESP32 DevKit V1) Air-Gapped Bridge (Wi-Fi/BT HARD-OFF)
struct BoardBConfig {
  u8 wifi_off=1u, bt_off=1u; // MUST BOTH BE OFF on Board B
  u32 uart_a_baud=115200u, uart_c_baud=115200u, watchdog_ms=2000u;
};
inline bool board_b_config_valid(const BoardBConfig& c) {
  return c.wifi_off == 1u && c.bt_off == 1u &&
         c.uart_a_baud == 115200u && c.uart_c_baud == 115200u &&
         c.watchdog_ms >= 500u && c.watchdog_ms <= 5000u;
}
enum class BridgeMsg : u8 { HEARTBEAT=0, VISION_STRIP=1, VOICE_CMD=2, ESTOP_HALT=3 };
struct BridgeFrame {
  u32 magic=0; u8 src=0, dst=0; BridgeMsg kind=BridgeMsg::HEARTBEAT;
  u16 seq=0, payload_len=0; u32 crc=0;
};
inline u32 bridge_frame_crc(const BridgeFrame& f) {
  return f.magic ^ (u32(f.src) << 24) ^ (u32(f.dst) << 16) ^
         (u32(f.kind) << 8) ^ (u32(f.seq) << 16) ^ u32(f.payload_len);
}
inline BridgeFrame make_bridge_frame(u8 src, u8 dst, BridgeMsg kind, u16 seq, u16 len) {
  BridgeFrame f{0x42445242u, src, dst, kind, seq, len, 0u}; // "BRDB"
  f.crc = bridge_frame_crc(f); return f;
}
inline bool bridge_frame_valid(const BridgeFrame& f) {
  return f.magic == 0x42445242u && f.src >= 1u && f.src <= 3u &&
         f.dst >= 1u && f.dst <= 3u && f.src != f.dst &&
         f.payload_len <= 512u && f.crc == bridge_frame_crc(f);
}
struct BridgeRouter {
  BoardBConfig cfg{}; u32 routed=0u, dropped=0u, last_hb_ms=0u; u8 estop_latched=0u;
  bool route(const BridgeFrame& f, u32 now_ms) {
    if (!board_b_config_valid(cfg) || !bridge_frame_valid(f)) { ++dropped; return false; }
    if (f.kind == BridgeMsg::ESTOP_HALT) { estop_latched = 1u; ++routed; return true; }
    if (estop_latched) { ++dropped; return false; }
    if (f.kind == BridgeMsg::HEARTBEAT) last_hb_ms = now_ms;
    ++routed; return true;
  }
  bool watchdog_expired(u32 now_ms) const {
    return now_ms >= last_hb_ms && (now_ms - last_hb_ms) > cfg.watchdog_ms;
  }
};
inline bool hw02_self_check() {
  BridgeRouter r;
  auto hb = make_bridge_frame(1u, 3u, BridgeMsg::HEARTBEAT, 1u, 0u);
  auto es = make_bridge_frame(3u, 1u, BridgeMsg::ESTOP_HALT, 2u, 0u);
  return board_b_config_valid(r.cfg) && r.route(hb, 1000u) && !r.watchdog_expired(2500u) &&
         r.watchdog_expired(3500u) && r.route(es, 3600u) && r.estop_latched == 1u;
}
} // namespace tr::hw
