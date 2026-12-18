#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::d07 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D07P41: Zero-alloc scratchpad watermark tracker
struct ScratchWatermark {
  u32 cap=0, cur=0, peak=0;
  bool alloc(u32 n) { if (cur+n>cap) return false; cur+=n; if (cur>peak) peak=cur; return true; }
  void reset() { cur=0; }
};
// D07P42: Cache thrash detector
inline bool is_cache_thrashing(u32 working_set, u32 cache_bytes, float miss_rate) {
  return working_set > cache_bytes && miss_rate > 0.25f;
}
// D07P43-P44: 16-byte inter-board bus frame header & validator
struct BusFrameHeader { u32 magic=0x54524257u, seq=0; u16 len=0, crc16=0; u8 src=0, dst=0, flg=0, pad=0; };
inline bool validate_bus_frame(const BusFrameHeader& h) {
  return h.magic==0x54524257u && h.len<=4096u && h.src!=h.dst;
}
// D07P45-P46: Per-layer IO budget & DMA-compute overlap efficiency
inline float bw_budget_ms_layer(float target_tps, u32 layers, float io_share) {
  return (target_tps>0.f && layers) ? ((1000.f/target_tps)/float(layers))*io_share : 0.f;
}
inline float stream_overlap_ratio(float t_io, float t_comp) {
  float sum = t_io + t_comp, mx = t_io > t_comp ? t_io : t_comp;
  return sum > 1e-6f ? mx / sum : 1.f;
}
// D07P47: Bulk 4-bit nibble stream pack & unpack
inline void bitpack_u4(const u8* in, u8* out, u32 n_pairs) {
  for (u32 i=0;i<n_pairs;++i) out[i] = u8((in[2*i]&15u) | ((in[2*i+1]&15u)<<4u));
}
inline void bitunpack_u4(const u8* in, u8* out, u32 n_pairs) {
  for (u32 i=0;i<n_pairs;++i) { out[2*i]=u8(in[i]&15u); out[2*i+1]=u8(in[i]>>4u); }
}
// D07P48-P50: Thermal burst cap, DRAM row hit rate & session stats
inline u32 thermal_burst_bytes(float temp_c) { return temp_c>=82.f ? 1024u : (temp_c>=72.f ? 2048u : 4096u); }
inline float dram_row_hit_rate(u32 seq_reads, u32 rand_reads) {
  u32 t = seq_reads + rand_reads; return t ? float(seq_reads)/float(t) : 0.f;
}
struct BwSessionStats { u64 bytes_r=0, bytes_w=0; u32 coalesced=0, rle_blks=0; };
} // namespace tr::d07
