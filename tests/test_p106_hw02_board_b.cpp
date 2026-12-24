#include <cstdio>
#include "hw02_board_b_bridge.hpp"
using namespace tr::hw;
int main() {
  int pass = 0;
  BoardBConfig cfg{};
  if (board_b_config_valid(cfg)) ++pass;
  auto c_wifi = cfg; c_wifi.wifi_off = 0u;
  auto c_bt = cfg; c_bt.bt_off = 0u;
  if (!board_b_config_valid(c_wifi) && !board_b_config_valid(c_bt)) ++pass;
  auto c_wdt = cfg; c_wdt.watchdog_ms = 100u;
  if (!board_b_config_valid(c_wdt)) ++pass;
  auto f1 = make_bridge_frame(1u, 3u, BridgeMsg::VISION_STRIP, 1u, 256u);
  if (bridge_frame_valid(f1)) ++pass;
  auto f_loop = make_bridge_frame(2u, 2u, BridgeMsg::HEARTBEAT, 2u, 0u);
  if (!bridge_frame_valid(f_loop)) ++pass;
  auto f_big = make_bridge_frame(1u, 3u, BridgeMsg::VISION_STRIP, 3u, 513u);
  if (!bridge_frame_valid(f_big)) ++pass;
  BridgeRouter r;
  if (r.route(f1, 100u) && r.routed == 1u) ++pass;
  auto hb = make_bridge_frame(3u, 1u, BridgeMsg::HEARTBEAT, 4u, 0u);
  if (r.route(hb, 500u) && !r.watchdog_expired(2500u) && r.watchdog_expired(2501u)) ++pass;
  auto es = make_bridge_frame(3u, 1u, BridgeMsg::ESTOP_HALT, 5u, 0u);
  if (r.route(es, 2600u) && r.estop_latched == 1u) ++pass;
  if (!r.route(f1, 2700u) && r.dropped == 1u) ++pass;
  BridgeRouter r_bad; r_bad.cfg.wifi_off = 0u;
  if (!r_bad.route(f1, 100u)) ++pass;
  if (hw02_self_check()) ++pass;
  std::printf("Phase 106 (HW-02 Board B Bridge) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
