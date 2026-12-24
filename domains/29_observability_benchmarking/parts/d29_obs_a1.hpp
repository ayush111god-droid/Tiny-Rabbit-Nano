#pragma once
#include <cstdint>
namespace tr::d29 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// D29P01-P03: Trace span & 8-span telemetry ring
struct TraceSpan { u32 span_id=0, parent_id=0, start_us=0, dur_us=0; u16 domain_id=0; u8 status=0; };
struct SpanRing8 {
  TraceSpan s[8]{}; u8 count=0;
  bool record(const TraceSpan& x) { if (count >= 8u || x.span_id == 0u) return false; s[count++] = x; return true; }
  u32 total_dur_us() const {
    u32 t = 0u; for (u8 i = 0u; i < count; ++i) t += s[i].dur_us;
    return t;
  }
};
// D29P04-P07: 4-bucket latency histogram, throughput tok/s & TTFT check
struct LatHist4 { u32 b[4]{}; }; // <10ms, <50ms, <200ms, >=200ms
inline void lat_hist_add(LatHist4& h, u32 ms) {
  u8 idx = ms < 10u ? 0u : (ms < 50u ? 1u : (ms < 200u ? 2u : 3u));
  ++h.b[idx];
}
inline float tokens_per_sec(u32 tokens, u32 elapsed_ms) {
  return elapsed_ms > 0u ? (float(tokens) * 1000.f / float(elapsed_ms)) : 0.f;
}
inline bool ttft_sla_ok(u32 ttft_ms, u32 max_ttft_ms) { return ttft_ms <= max_ttft_ms; }
// D29P08-P10: Memory watermark, PSRAM usage per-mille & Kalachakra window active
struct MemWatermark { u32 cur_kb=0, peak_kb=0, cap_kb=0; };
inline void mem_wm_update(MemWatermark& m, u32 now_kb) {
  m.cur_kb = now_kb; if (now_kb > m.peak_kb) m.peak_kb = now_kb;
}
inline u16 mem_util_pm(u32 used_kb, u32 cap_kb) {
  return cap_kb ? u16((u64(used_kb) * 1000ull) / u64(cap_kb)) : 1000u;
}
inline bool kalachakra_window_active(u32 now_ms, u32 win_start_ms, u32 win_len_ms) {
  return now_ms >= win_start_ms && (now_ms - win_start_ms) < win_len_ms;
}
} // namespace tr::d29
