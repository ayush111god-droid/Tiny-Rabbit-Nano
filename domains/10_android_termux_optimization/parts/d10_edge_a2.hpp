#pragma once
#include <cstdint>
#include "d10_edge_a1.hpp"
namespace tr::d10 {
// D10P11: ESP32-CAM 512KB SHILPA-KITBASH PSRAM strip buffer planner
struct PsramStripPlan { u32 strip_h=0, num_strips=0, strip_bytes=0; };
inline PsramStripPlan plan_psram_strips(u32 w, u32 h, u32 bpp, u32 max_bytes=524288u) {
  if (!w || !h || !bpp) return {};
  u32 row_b = w * bpp, sh = max_bytes / row_b;
  if (!sh) sh = 1u;
  if (sh > h) sh = h;
  return {sh, (h + sh - 1u) / sh, sh * row_b};
}
// D10P12: 3-Board ESP32 cluster roles (Board B Wi-Fi/BT OFF policy)
enum class ClusterRole : u8 { CAM_A=0, BRIDGE_NO_RF_B=1, VOICE_STOP_C=2, HOST_TERMUX=3 };
inline bool cluster_rf_allowed(ClusterRole r) { return r != ClusterRole::BRIDGE_NO_RF_B; }
// D10P13: 16-slot lock-free fixed ring logger
struct RingLog16 {
  u16 codes[16]{}; u8 wr=0, cnt=0;
  void push(u16 c) { codes[wr++&15u]=c; if (cnt<16u) ++cnt; }
  u16 latest() const { return cnt ? codes[(wr-1u)&15u] : 0u; }
};
// D10P14: External SPI chip voltage safety interlock (unwired until verified)
struct SpiVoltageGuard {
  bool part_verified=false; u16 chip_mv=0, rail_mv=3300;
  bool can_enable() const { return part_verified && chip_mv==rail_mv && rail_mv==3300u; }
};
// D10P15-P16: 15GB GLUTTONY SD quota & Termux wakelock policy
struct SdGluttonyQuota {
  u32 cap_mb=15360, used_mb=0;
  bool reserve(u32 mb) { if (used_mb+mb>cap_mb) return false; used_mb+=mb; return true; }
  u32 free_mb() const { return cap_mb>=used_mb ? cap_mb-used_mb : 0u; }
};
inline bool hold_termux_wakelock(bool active_job, u8 soc_pct, bool charging) {
  return active_job && (charging || soc_pct >= 20u);
}
// D10P17-P19: Maxim CRC-8, exponential retry backoff & boot status flags
inline u8 crc8_maxim(const u8* d, u32 n) {
  u8 c=0;
  for (u32 i=0;i<n;++i) {
    c ^= d[i];
    for (int b=0;b<8;++b) c = (c & 1u) ? u8((c>>1u)^0x8Cu) : u8(c>>1u);
  }
  return c;
}
struct RetryBackoff {
  u32 cur_ms=50, max_ms=3200;
  u32 next() { u32 v=cur_ms; cur_ms = (cur_ms*2u > max_ms) ? max_ms : cur_ms*2u; return v; }
  void reset() { cur_ms=50; }
};
enum BootFlag : u8 { BF_SD=1, BF_PSRAM=2, BF_VC02=4, BF_STOP_OK=8, BF_SPI_SAFE=16 };
inline bool boot_ready(u8 flags) { return (flags & (BF_SD|BF_PSRAM|BF_STOP_OK|BF_SPI_SAFE)) == (BF_SD|BF_PSRAM|BF_STOP_OK|BF_SPI_SAFE); }
// D10P20: Domain 10-A self-check
inline bool edge_a_self_check() {
  SpiVoltageGuard sg;
  auto sp = plan_psram_strips(640, 480, 3);
  return !sg.can_enable() && !cluster_rf_allowed(ClusterRole::BRIDGE_NO_RF_B) &&
         sp.strip_bytes <= 524288u && sp.num_strips > 0u;
}
} // namespace tr::d10
