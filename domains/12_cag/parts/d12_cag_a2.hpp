#pragma once
#include <cstdint>
#include "d12_cag_a1.hpp"
namespace tr::d12 {
// D12P11-P12: CAG storage tier selector & incremental edit delta patch
enum class CagTier : u8 { HOT_RAM=0, WARM_MMAP=1, COLD_SD=2 };
inline CagTier select_cag_tier(u32 freq, u64 bytes, u64 free_ram_b) {
  if (freq >= 4u && cag_fits_ram(bytes, free_ram_b)) return CagTier::HOT_RAM;
  return freq >= 1u ? CagTier::WARM_MMAP : CagTier::COLD_SD;
}
inline u32 cag_delta_recompute_toks(u32 total_toks, u32 edit_pos) {
  return edit_pos >= total_toks ? 0u : (total_toks - edit_pos);
}
// D12P13-P15: KV checksum, prefix reuse permille & cost-aware eviction score
inline u32 kv_prefix_checksum(const u8* d, u32 n) {
  u32 h=2166136261u; for (u32 i=0;i<n;++i) { h^=d[i]; h*=16777619u; } return h;
}
inline u32 cag_reuse_pm(u32 shared_toks, u32 total_toks) {
  if (!total_toks) return 0u;
  u32 s = shared_toks > total_toks ? total_toks : shared_toks;
  return (s * 1000u) / total_toks;
}
inline u32 cag_evict_priority(u32 freq, u32 age_ticks, u32 size_kb) {
  u32 den = 1u + age_ticks * (size_kb ? size_kb : 1u);
  return (freq * 1000u) / den;
}
// D12P16-P18: Slot reader lock, page-aligned prefix boundary & CAG metrics
struct CagSlotLock {
  u16 readers=0;
  void acquire() { ++readers; }
  void release() { if (readers) --readers; }
  bool can_evict() const { return readers == 0u; }
};
inline u32 cag_align_page_down(u32 toks, u32 page_toks=16u) {
  return page_toks ? (toks / page_toks) * page_toks : toks;
}
struct CagMetrics {
  u32 prompts=0, hits=0; u64 saved_toks=0;
  void record(bool hit, u32 saved=0u) { ++prompts; if (hit) { ++hits; saved_toks+=saved; } }
  u32 hit_pm() const { return prompts ? (hits*1000u)/prompts : 0u; }
};
// D12P19-P20: "TRCG" 16B serialized CAG header & D12-A self-check
struct CagDiskHdr {
  u32 magic=0x47435254u; u16 ver=1, layers=0; u32 toks=0, crc=0;
  bool valid() const { return magic==0x47435254u && ver>=1u && layers>0u && toks>0u; }
};
inline bool cag_a_self_check() {
  const u32 a[3]={1,2,3}, b[3]={1,2,9};
  CagPrefixTable8 tb; u64 k = prefix_hash_tokens(a, 2u); tb.put(k, true);
  CagDiskHdr hdr; hdr.layers=12u; hdr.toks=512u;
  return longest_common_prefix(a, 3u, b, 3u) == 2u && tb.find_hit(k) >= 0 &&
         cag_ttft_speedup(900u, 100u) == 10.f && hdr.valid();
}
} // namespace tr::d12
