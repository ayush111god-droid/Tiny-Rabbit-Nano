#include <cstdio>
#include "hw01_board_a_esp32cam.hpp"
using namespace tr::hw;
int main() {
  int pass = 0;
  BoardAConfig cfg{};
  if (board_a_config_valid(cfg)) ++pass;
  auto c_4bit = cfg; c_4bit.sd_1bit_mode = 0u;
  if (!board_a_config_valid(c_4bit)) ++pass;
  auto c_psram = cfg; c_psram.psram_bytes = 2097152u;
  if (!board_a_config_valid(c_psram)) ++pass;
  auto c_strip = cfg; c_strip.strip_buf_bytes = BOARD_A_STRIP_MAX + 1u;
  if (!board_a_config_valid(c_strip)) ++pass;
  auto c_baud = cfg; c_baud.uart_baud = 9600u;
  if (!board_a_config_valid(c_baud)) ++pass;
  auto c_sd = cfg; c_sd.gluttony_used_bytes = SD_GLUTTONY_CAP_BYTES + 1ULL;
  if (!board_a_config_valid(c_sd)) ++pass;
  if (board_a_strips_needed(320u, 240u, 2u, BOARD_A_STRIP_MAX) == 1u) ++pass;
  if (board_a_strips_needed(1600u, 1200u, 2u, BOARD_A_STRIP_MAX) == 8u) ++pass;
  if (board_a_strips_needed(0u, 240u, 2u, BOARD_A_STRIP_MAX) == 0u) ++pass;
  auto t = make_board_a_telemetry(42u, 8u, 3145728u);
  if (board_a_tel_valid(t)) ++pass;
  t.free_psram = BOARD_A_PSRAM_BYTES + 1u;
  if (!board_a_tel_valid(t)) ++pass;
  if (hw01_self_check()) ++pass;
  std::printf("Phase 105 (HW-01 Board A ESP32-CAM) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
