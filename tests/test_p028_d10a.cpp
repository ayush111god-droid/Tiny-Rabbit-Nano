#include <cstdio>
#include "d10_edge_a2.hpp"
using namespace tr::d10;

int main() {
  int pass = 0;
  auto cam = edge_profile_for(EdgeTarget::ESP32_CAM);
  auto tmx = edge_profile_for(EdgeTarget::ANDROID_TERMUX);
  if (cam.psram_kb == 4096u && !cam.neon && tmx.neon && tmx.vulkan) ++pass;

  HeapGuard hg{1024, 0, 0};
  WatchdogTimer wdt{1000, 0, 0};
  if (hg.alloc(600) && !hg.alloc(500) && hg.peak == 600u && !wdt.tick(500) && wdt.tick(600) && wdt.resets == 1u) ++pass;

  if (battery_governor(80, true, 35.f) == PowerMode::PERF &&
      battery_governor(20, false, 35.f) == PowerMode::ECO &&
      battery_governor(90, true, 46.f) == PowerMode::SLEEP) ++pass;

  const u8 pl[3]={1, 2, 3}; UartFrame uf; uf.board=2; uf.op=7; uf.len=3; uf.seal(pl);
  if (uf.verify(pl) && uart_baud_err_pm(80000000u, 115200u) <= 5u) ++pass;

  GpioStopLatch st; st.sample(true);
  EdgeClockSync cs; cs.adjust(1000000, 999500);
  if (st.latched && !st.clear_if_safe(false, true) && st.clear_if_safe(true, true) &&
      sd_align_32k(32769u) == 65536u && sd_clusters_32k(32769u) == 2u && cs.synced_us(1000) == 1500) ++pass;

  auto sp = plan_psram_strips(800, 600, 3, 524288u);
  if (sp.strip_h == 218u && sp.num_strips == 3u && sp.strip_bytes <= 524288u) ++pass;

  RingLog16 rl; rl.push(0x10); rl.push(0x2A);
  if (!cluster_rf_allowed(ClusterRole::BRIDGE_NO_RF_B) && cluster_rf_allowed(ClusterRole::CAM_A) &&
      rl.cnt == 2u && rl.latest() == 0x2Au) ++pass;

  SpiVoltageGuard sg;
  bool blocked_unverified = !sg.can_enable();
  sg.part_verified = true; sg.chip_mv = 1800; bool blocked_1v8 = !sg.can_enable();
  sg.chip_mv = 3300; bool allowed_3v3 = sg.can_enable();
  if (blocked_unverified && blocked_1v8 && allowed_3v3) ++pass;

  SdGluttonyQuota sq; RetryBackoff rb;
  const u8 msg[4]={'T','R','1','0'};
  if (sq.reserve(10000) && !sq.reserve(6000) && sq.free_mb() == 5360u &&
      hold_termux_wakelock(true, 50, false) && !hold_termux_wakelock(true, 10, false) &&
      crc8_maxim(msg, 4u) != 0u && rb.next() == 50u && rb.next() == 100u &&
      boot_ready(BF_SD | BF_PSRAM | BF_STOP_OK | BF_SPI_SAFE)) ++pass;

  if (edge_a_self_check()) ++pass;

  std::printf("Phase 028 (D10-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
