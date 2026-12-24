#include <cstdio>
#include "hw03_board_c_vc02_safety.hpp"
using namespace tr::hw;
int main() {
  int pass = 0;
  BoardCConfig cfg{};
  if (board_c_config_valid(cfg)) ++pass;
  auto spi_unv = cfg; spi_unv.spi_chip_wired = 1u;
  if (!board_c_config_valid(spi_unv)) ++pass;
  auto spi_1v8 = cfg; spi_1v8.spi_chip_wired = 1u; spi_1v8.spi_part_verified = 1u; spi_1v8.spi_voltage_mv = 1800u;
  if (!board_c_config_valid(spi_1v8)) ++pass;
  auto spi_3v3 = cfg; spi_3v3.spi_chip_wired = 1u; spi_3v3.spi_part_verified = 1u; spi_3v3.spi_voltage_mv = 3300u;
  if (board_c_config_valid(spi_3v3)) ++pass;
  auto bad_pin = cfg; bad_pin.gpio4_stop_pin = 5u;
  if (!board_c_config_valid(bad_pin)) ++pass;
  auto vf = make_vc02_frame(VC02_CMD_STOP, 850u);
  if (vc02_frame_valid(vf) && robot_stop_triggered(false, vf)) ++pass;
  auto wf = make_vc02_frame(VC02_CMD_WAKE, 900u);
  if (!robot_stop_triggered(false, wf) && robot_stop_triggered(true, wf)) ++pass;
  auto bad_vf = vf; bad_vf.checksum ^= 0xFFu;
  if (!vc02_frame_valid(bad_vf) && !robot_stop_triggered(false, bad_vf)) ++pass;
  bool c1 = false, c2 = false;
  if (tmr_vote_2of3(7u, 7u, 2u, c1) == 7u && c1) ++pass;
  if (tmr_vote_2of3(1u, 2u, 3u, c2) == 0u && !c2) ++pass;
  if (hw01_self_check() && hw02_self_check()) ++pass;
  if (hw03_self_check()) ++pass;
  std::printf("Phase 107 (HW-03 Board C VC-02 & Safety) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
