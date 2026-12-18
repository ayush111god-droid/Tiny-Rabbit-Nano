#pragma once
#include <cstdint>
#include "d10_edge_b1.hpp"
namespace tr::d10 {
// D10P31: Termux length-prefixed IPC pipe frame check
struct TermuxPipeMsg {
  u32 len=0; u16 type=0, flags=0;
  bool valid() const { return len>0u && len<=65536u; }
};
// D10P32-P33: ESP32 CPU freq governor (80/160/240 MHz) & brownout guard
inline u16 esp32_cpu_mhz(u8 load_pct, float temp_c) {
  if (temp_c>=75.f || load_pct<25u) return 80u;
  return (load_pct>=70u && temp_c<65.f) ? 240u : 160u;
}
struct BrownoutGuard {
  u16 warn_mv=3000, crit_mv=2850;
  bool must_flush_sleep(u16 rail_mv) const { return rail_mv <= crit_mv; }
  bool low_voltage(u16 rail_mv) const { return rail_mv <= warn_mv; }
};
// D10P34-P35: Flash/SD wear counter & A/B OTA partition state machine
struct FlashWearCounter {
  u32 writes=0, max_writes=100000;
  void record(u32 n=1u) { writes+=n; }
  u32 pct_used() const { return max_writes ? (writes*100u)/max_writes : 100u; }
  bool warn() const { return pct_used() >= 80u; }
};
struct OtaSlotState {
  u8 active=0; bool pending_verify=false;
  void stage_next() { active ^= 1u; pending_verify=true; }
  void confirm() { pending_verify=false; }
  void rollback() { if (pending_verify) { active ^= 1u; pending_verify=false; } }
};
// D10P36-P38: Deep-sleep planner, task priority & packet loss tracker
struct DeepSleepPlan { u64 sleep_us=0; u8 wake_mask=0; };
inline DeepSleepPlan plan_deep_sleep(u32 idle_sec, bool voice_en) {
  u8 mask = 1u | 2u | (voice_en ? 4u : 0u);
  return {u64(idle_sec) * 1000000ull, mask};
}
enum class EdgeTask : u8 { ROBOT_STOP=0, VC02_VOICE=1, CAM_CAPTURE=2, INFERENCE=3, GLUTTONY_BG=4 };
inline u8 edge_task_prio(EdgeTask t) { return u8(5u - u8(t)); }
struct PacketLossTracker {
  u32 tx=0, ack=0;
  void sent(bool ok) { ++tx; if (ok) ++ack; }
  u32 loss_pm() const { return tx ? ((tx-ack)*1000u)/tx : 0u; }
};
// D10P39-P40: Cross-platform ABI parity & D10-B self-check
inline bool parity_abi_ok() {
  return sizeof(u16)==2u && sizeof(u32)==4u && sizeof(u64)==8u && sizeof(float)==4u && sizeof(RpcHeader)==12u;
}
inline bool edge_b_self_check() {
  SdMmc1BitCfg sd; BrownoutGuard bg; OtaSlotState ota; ota.stage_next(); ota.rollback();
  return decode_vc02_code(0x02)==Vc02Cmd::STOP && sd.valid() && bg.must_flush_sleep(2800) &&
         ota.active==0u && !ota.pending_verify && parity_abi_ok();
}
} // namespace tr::d10
