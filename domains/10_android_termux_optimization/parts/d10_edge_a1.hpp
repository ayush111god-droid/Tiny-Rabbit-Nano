#pragma once
#include <cstdint>
namespace tr::d10 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D10P01-P02: Edge target enum & hardware capability profile
enum class EdgeTarget : u8 { ESP32_CAM=0, ESP32_DEVKIT=1, ANDROID_TERMUX=2, PC_DESKTOP=3 };
struct EdgeProfile { u8 cores; u32 ram_kb, psram_kb; bool neon, vulkan; u32 mw_cap; };
inline EdgeProfile edge_profile_for(EdgeTarget t) {
  switch (t) {
    case EdgeTarget::ESP32_CAM:      return {2, 520, 4096, false, false, 1500};
    case EdgeTarget::ESP32_DEVKIT:   return {2, 520, 0,    false, false, 1000};
    case EdgeTarget::ANDROID_TERMUX: return {8, 4194304, 0, true, true, 5000};
    default:                         return {16, 16777216, 0, true, true, 65000};
  }
}
// D10P03-P04: Zero-OOM heap guard & software watchdog timer
struct HeapGuard {
  u32 cap=0, used=0, peak=0;
  bool alloc(u32 b) { if (used+b>cap) return false; used+=b; if (used>peak) peak=used; return true; }
  void release(u32 b) { used = used>b ? used-b : 0u; }
  u32 avail() const { return cap>=used ? cap-used : 0u; }
};
struct WatchdogTimer {
  u32 limit_ms=5000, elapsed_ms=0, resets=0;
  void feed() { elapsed_ms=0; }
  bool tick(u32 dt_ms) { elapsed_ms+=dt_ms; if (elapsed_ms>=limit_ms) { ++resets; return true; } return false; }
};
// D10P05: Battery & thermal power governor
enum class PowerMode : u8 { PERF=0, BALANCED=1, ECO=2, SLEEP=3 };
inline PowerMode battery_governor(u8 soc_pct, bool charging, float temp_c) {
  if (temp_c>=45.f || (!charging && soc_pct<=10u)) return PowerMode::SLEEP;
  if (!charging && soc_pct<=25u) return PowerMode::ECO;
  return (charging && temp_c<38.f) ? PowerMode::PERF : PowerMode::BALANCED;
}
// D10P06-P07: 115200-baud UART frame & baud error in permille
struct UartFrame {
  u8 s0=0xAA, s1=0x55, board=0, op=0, len=0, xsum=0;
  void seal(const u8* p) { u8 x=board^op^len; for (u8 i=0;i<len;++i) x^=p[i]; xsum=x; }
  bool verify(const u8* p) const {
    if (s0!=0xAA || s1!=0x55) return false;
    u8 x=board^op^len; for (u8 i=0;i<len;++i) x^=p[i]; return x==xsum;
  }
};
inline u32 uart_baud_err_pm(u32 clk_hz, u32 baud) {
  if (!baud) return 1000u;
  u32 div=(clk_hz+baud/2u)/baud; if (!div) return 1000u;
  u32 act=clk_hz/div; u32 diff=act>baud ? act-baud : baud-act;
  return (diff*1000u)/baud;
}
// D10P08-P10: GPIO 4 ROBOT_STOP latch, 32KB FAT32 cluster align & clock sync
struct GpioStopLatch {
  bool latched=false;
  void sample(bool pin_low) { if (pin_low) latched=true; }
  bool clear_if_safe(bool pin_high, bool manual_ack) { if (pin_high&&manual_ack) latched=false; return !latched; }
};
inline u32 sd_align_32k(u32 bytes) { return (bytes + 32767u) & ~32767u; }
inline u32 sd_clusters_32k(u32 bytes) { return (bytes + 32767u) / 32768u; }
struct EdgeClockSync {
  int64_t offset_us=0;
  void adjust(int64_t host_us, int64_t local_us) { offset_us = host_us - local_us; }
  int64_t synced_us(int64_t local_us) const { return local_us + offset_us; }
};
} // namespace tr::d10
