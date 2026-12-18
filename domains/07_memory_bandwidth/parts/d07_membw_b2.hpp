#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "d07_membw_b1.hpp"
namespace tr::d07 {
// D07P31: Hardware-aligned DMA burst chunk planner
struct DmaBurstPlan { u32 chunks, last_bytes; };
inline DmaBurstPlan plan_dma_bursts(u32 total, u32 max_chunk) {
  if (!total || !max_chunk) return {0u, 0u};
  u32 full = total / max_chunk, rem = total % max_chunk;
  return rem ? DmaBurstPlan{full + 1u, rem} : DmaBurstPlan{full, max_chunk};
}
// D07P32: EWMA streaming bandwidth meter (MB/s)
struct BwEwmaMeter {
  float mbps = 0.f; bool init = false;
  void record(u64 bytes, float ms) {
    float cur = ms > 1e-6f ? (float(bytes) / (ms * 1000.f)) : 0.f;
    mbps = init ? (0.8f * mbps + 0.2f * cur) : cur; init = true;
  }
};
// D07P33-P34: Cache-line span & false-sharing guard
inline u32 cache_line_span(uintptr_t addr, size_t len, size_t line) {
  if (!len || !line) return 0u;
  return u32(((addr + len - 1u) / line) - (addr / line) + 1u);
}
inline bool false_sharing_safe(uintptr_t a, uintptr_t b, size_t line) {
  uintptr_t d = a > b ? (a - b) : (b - a); return d >= line;
}
// D07P35-P36: Circular ring copy-in & copy-out with wrap-around
inline void ring_copy_in(u8* ring, u32 cap, u32 pos, const u8* src, u32 len) {
  for (u32 i=0; i<len; ++i) ring[(pos + i) % cap] = src[i];
}
inline void ring_copy_out(const u8* ring, u32 cap, u32 pos, u8* dst, u32 len) {
  for (u32 i=0; i<len; ++i) dst[i] = ring[(pos + i) % cap];
}
// D07P37-P39: SPI PSRAM peak BW, prefetch depth & Fletcher-16 checksum
inline float spi_psram_mbps(float clk_mhz, u8 bus_bits, float eff) {
  return (clk_mhz * float(bus_bits) / 8.f) * eff;
}
inline u8 prefetch_queue_depth(float read_ms, float comp_ms) {
  if (comp_ms <= 1e-6f) return 8u;
  u32 d = u32(std::ceil(read_ms / comp_ms));
  return u8(d < 1u ? 1u : (d > 8u ? 8u : d));
}
inline u16 fletcher16(const u8* d, size_t n) {
  u32 s1=0, s2=0;
  for (size_t i=0; i<n; ++i) { s1 = (s1 + d[i]) % 255u; s2 = (s2 + s1) % 255u; }
  return u16((s2 << 8u) | s1);
}
// D07P40: D07-B self-check
inline bool membw_b_self_check() {
  u8 ring[8]{}, src[5]={1,2,3,4,5}, dst[5]{};
  ring_copy_in(ring, 8u, 6u, src, 5u); ring_copy_out(ring, 8u, 6u, dst, 5u);
  for (int i=0;i<5;++i) if (src[i]!=dst[i]) return false;
  return fletcher16(src, 5u) != 0u;
}
} // namespace tr::d07
