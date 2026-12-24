#pragma once
#include <cstdint>
#include "hw02_board_b_bridge.hpp"
namespace tr::hw {
// Phase 107 (HW-03): Board C (ESP32 DevKit V1) VC-02 Voice + GPIO 4 ROBOT_STOP + SPI Lock
constexpr u32 VC02_UART_BAUD   = 115200u; // AI-Thinker VC-02 115200 8N1
constexpr u8  GPIO4_ROBOT_STOP = 4u;
constexpr u8  VC02_CMD_STOP    = 0x01u;
constexpr u8  VC02_CMD_WAKE    = 0x02u;

struct BoardCConfig {
  u32 vc02_baud=VC02_UART_BAUD;
  u8 gpio4_stop_pin=GPIO4_ROBOT_STOP;
  u8 spi_chip_wired=0u;      // MUST remain 0 until laser-printed part confirms voltage
  u8 spi_part_verified=0u;
  u16 spi_voltage_mv=0u;     // Only 3300 mV safe for direct ESP32 3.3V SPI (1800 mV needs level shifter)
};
inline bool spi_external_safe(const BoardCConfig& c) {
  if (!c.spi_chip_wired) return true;
  return c.spi_part_verified == 1u && c.spi_voltage_mv == 3300u;
}
inline bool board_c_config_valid(const BoardCConfig& c) {
  return c.vc02_baud == VC02_UART_BAUD && c.gpio4_stop_pin == GPIO4_ROBOT_STOP &&
         spi_external_safe(c);
}
struct Vc02Frame { u16 header=0; u8 cmd_id=0; u16 conf_pm=0; u8 checksum=0; };
inline u8 vc02_crc(const Vc02Frame& f) {
  return u8((f.header & 0xFFu) ^ (f.header >> 8) ^ f.cmd_id ^ (f.conf_pm & 0xFFu) ^ (f.conf_pm >> 8));
}
inline Vc02Frame make_vc02_frame(u8 cmd_id, u16 conf_pm) {
  Vc02Frame f{0xAA55u, cmd_id, conf_pm, 0u}; f.checksum = vc02_crc(f); return f;
}
inline bool vc02_frame_valid(const Vc02Frame& f) {
  return f.header == 0xAA55u && f.cmd_id != 0u && f.conf_pm <= 1000u && f.checksum == vc02_crc(f);
}
inline bool robot_stop_triggered(bool gpio4_active, const Vc02Frame& f) {
  if (gpio4_active) return true;
  return vc02_frame_valid(f) && f.cmd_id == VC02_CMD_STOP && f.conf_pm >= 600u;
}
// 3-Board TMR 2-of-3 majority voter (Board A, Board B, Board C)
inline u8 tmr_vote_2of3(u8 a, u8 b, u8 c, bool& consensus) {
  if (a == b || a == c) { consensus = true; return a; }
  if (b == c) { consensus = true; return b; }
  consensus = false; return 0u;
}
inline bool hw03_self_check() {
  BoardCConfig cfg{};
  auto stop_f = make_vc02_frame(VC02_CMD_STOP, 950u);
  auto wake_f = make_vc02_frame(VC02_CMD_WAKE, 900u);
  bool ok = false;
  u8 v = tmr_vote_2of3(1u, 1u, 0u, ok);
  return board_c_config_valid(cfg) && robot_stop_triggered(false, stop_f) &&
         !robot_stop_triggered(false, wake_f) && robot_stop_triggered(true, wake_f) &&
         ok && v == 1u;
}
} // namespace tr::hw
