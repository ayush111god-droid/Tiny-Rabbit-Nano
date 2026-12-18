#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::d06 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D06P41-P42: 8-sequence KV table & lowest-priority preemption selector
struct KvSeqSlot { u32 id, len; u16 n_blks; u8 prio, active; };
struct KvSeqTable8 {
  KvSeqSlot s[8]{};
  int add(u32 id, u8 prio) {
    for (int i=0;i<8;++i) if (!s[i].active) { s[i]={id,0,0,prio,1}; return i; }
    return -1;
  }
  int select_preempt() const {
    int best=-1; u8 bp=255;
    for (int i=0;i<8;++i) if (s[i].active && s[i].prio<bp) { bp=s[i].prio; best=i; }
    return best;
  }
};
// D06P43-P45: Fragmentation ratio, defrag trigger & in-place compaction
inline float kv_fragmentation_ratio(u32 used_toks, u32 alloc_blks, u32 blk_toks) {
  u32 cap = alloc_blks * blk_toks;
  return (cap && used_toks<=cap) ? float(cap - used_toks)/float(cap) : 0.f;
}
inline bool kv_defrag_needed(float frag, u32 free_blks, u32 total_blks) {
  return frag > 0.35f && total_blks && (float(free_blks)/float(total_blks) < 0.25f);
}
inline u32 kv_compact_indices(u32* idx, const u8* keep, u32 n) {
  u32 w=0; for (u32 i=0;i<n;++i) if (keep[i]) idx[w++]=idx[i]; return w;
}
// D06P46-P47: 32-block pin mask & pinned-safe LRU evictor
struct KvPinMask32 {
  u32 m=0;
  void pin(u32 b) { if (b<32u) m|=(1u<<b); }
  void unpin(u32 b) { if (b<32u) m&=~(1u<<b); }
  bool pinned(u32 b) const { return b<32u && (m&(1u<<b)); }
};
inline int kv_evict_lru_unpinned(const u32* ts, u32 n, const KvPinMask32& pins) {
  int best=-1; u32 oldest=0xFFFFFFFFu;
  for (u32 i=0;i<n && i<32u;++i) if (!pins.pinned(i) && ts[i]<oldest) { oldest=ts[i]; best=int(i); }
  return best;
}
// D06P48-P50: FAT32 32KB cluster calc, thermal ctx cap & telemetry
inline u32 kv_sd_clusters_32k(u64 swap_bytes) { return u32((swap_bytes + 32767ull) / 32768ull); }
inline u32 kv_thermal_ctx_cap(u32 max_ctx, float temp_c) {
  return temp_c>=82.f ? (max_ctx/4u) : (temp_c>=72.f ? (max_ctx/2u) : max_ctx);
}
struct KvTelemetry { u32 allocs=0, evicts=0, swap_out=0, swap_in=0, cow=0; };
} // namespace tr::d06
