#pragma once
#include <cstdint>
#include "d19_ctx_b1.hpp"
namespace tr::d19 {
// D19P31-P32: 8-entry compaction checkpoint ledger & FNV-1a chain digest
struct CtxCheckpoint { u32 epoch=0, summary_hash=0, total_toks=0; u16 segs=0; u8 verified=0; };
struct CtxLedger8 {
  CtxCheckpoint cp[8]{}; u8 count=0;
  bool record(const CtxCheckpoint& c) { if (count >= 8u) return false; cp[count++] = c; return true; }
};
inline u32 ctx_ledger_hash(const CtxLedger8& led) {
  u32 h = 2166136261u;
  for (u8 i=0; i<led.count; ++i) {
    h ^= led.cp[i].epoch ^ led.cp[i].summary_hash; h *= 16777619u;
    h ^= led.cp[i].total_toks ^ u32(led.cp[i].segs); h *= 16777619u;
  }
  return h;
}
// D19P33-P36: Sliding stride check, proportional budget share, truncation cap & needle recall
inline bool ctx_sliding_stride_ok(u32 win_sz, u32 stride) { return stride > 0u && stride <= win_sz; }
inline u32 ctx_dynamic_budget_share(u32 avail_toks, u16 weight_pm) {
  u32 w = weight_pm > 1000u ? 1000u : weight_pm;
  return u32((u64(avail_toks) * u64(w)) / 1000ull);
}
inline u32 ctx_overflow_truncate_len(u32 seg_toks, u32 rem_budget) {
  return seg_toks < rem_budget ? seg_toks : rem_budget;
}
inline float ctx_needle_recall_rate(u32 found, u32 total) { return total ? float(found) / float(total) : 1.f; }
// D19P37-P40: 32KB FAT32 SD swap alignment, pressure level, digest & D19-B self-check
inline u32 ctx_sd_swap_aligned_bytes(u32 raw_bytes) {
  return (raw_bytes + 32767u) & ~32767u;
}
inline u8 ctx_pressure_level(u16 util_pm) {
  if (util_pm < 600u) return 0u;
  if (util_pm < 800u) return 1u;
  if (util_pm < 950u) return 2u;
  return 3u;
}
inline u32 ctx_b_digest(u32 led_h, u32 freed_b) { return led_h ^ (freed_b * 2654435761u); }
inline bool ctx_b_self_check() {
  PagedKvTable16 kv; int id = kv.alloc(0x11u, 1u);
  u32 st=0, ln=0; bool sh = ring_attn_shard_range(100u, 1u, 3u, st, ln);
  return id == 0 && kv.share(0u) && kv.blk[0].ref_cnt == 2u && sh && ln == 33u &&
         ctx_sd_swap_aligned_bytes(1000u) == 32768u && ctx_pressure_level(850u) == 2u;
}
} // namespace tr::d19
