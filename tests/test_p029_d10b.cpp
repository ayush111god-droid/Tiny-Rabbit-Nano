#include <cstdio>
#include "d10_edge_b2.hpp"
using namespace tr::d10;

int main() {
  int pass = 0;
  Vc02Debounce db;
  if (decode_vc02_code(0x01) == Vc02Cmd::WAKE && decode_vc02_code(0x99) == Vc02Cmd::NONE &&
      db.accept(0x01, 1000) && !db.accept(0x01, 1200) && db.accept(0x01, 1500)) ++pass;

  u32 w=0, h=0; ov2640_dims(Ov2640Mode::QVGA, w, h);
  if (w == 320u && h == 240u && ov2640_rgb565_bytes(Ov2640Mode::QVGA) == 153600u) ++pass;

  SdMmc1BitCfg sd; SdChunkReader cr{70000u, 0u, 32768u};
  u32 c1 = cr.next_len(); cr.advance(c1);
  u32 c2 = cr.next_len(); cr.advance(c2);
  u32 c3 = cr.next_len(); cr.advance(c3);
  if (sd.valid() && c1 == 32768u && c2 == 32768u && c3 == 4464u && cr.eof()) ++pass;

  if (rpc_next_hop(0u, 2u) == 1u && rpc_next_hop(2u, 0u) == 1u && rpc_next_hop(1u, 3u) == 3u) ++pass;

  RingByteBuf64 rb; rb.push(0x34); rb.push(0x12);
  u8 raw[4]={0x78, 0x56, 0x34, 0x12}; u8 a=0, b=0; rb.pop(a); rb.pop(b);
  HeartbeatMonitor hm; hm.beat(1000);
  if (a == 0x34 && b == 0x12 && le16_read(raw) == 0x5678u && le32_read(raw) == 0x12345678u &&
      hm.alive(3500) && !hm.alive(5000)) ++pass;

  TermuxPipeMsg pm{1024u, 1u, 0u}; BrownoutGuard bg;
  if (pm.valid() && esp32_cpu_mhz(80, 50.f) == 240u && esp32_cpu_mhz(10, 50.f) == 80u &&
      bg.must_flush_sleep(2800) && !bg.must_flush_sleep(3200)) ++pass;

  FlashWearCounter fw{85000, 100000}; OtaSlotState ota;
  ota.stage_next(); bool staged = (ota.active == 1u && ota.pending_verify);
  ota.confirm();
  if (fw.warn() && staged && ota.active == 1u && !ota.pending_verify) ++pass;

  auto ds = plan_deep_sleep(30, true);
  if (ds.sleep_us == 30000000ull && ds.wake_mask == 7u &&
      edge_task_prio(EdgeTask::ROBOT_STOP) > edge_task_prio(EdgeTask::GLUTTONY_BG)) ++pass;

  PacketLossTracker pl; pl.sent(true); pl.sent(false); pl.sent(true); pl.sent(true);
  if (pl.loss_pm() == 250u && parity_abi_ok()) ++pass;

  if (edge_b_self_check()) ++pass;

  std::printf("Phase 029 (D10-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
