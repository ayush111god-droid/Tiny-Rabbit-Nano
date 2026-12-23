#pragma once
#include <cstdint>
namespace tr::d19 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D19P21-P22: 16-block Paged KV table (alloc/share/release) & block ceiling
struct KvBlockMeta { u16 block_id=0, ref_cnt=0; u32 prefix_hash=0; u8 tier=1, dirty=0; };
struct PagedKvTable16 {
  KvBlockMeta blk[16]{};
  int alloc(u32 ph, u8 tier=1u) {
    for (int i=0; i<16; ++i) if (blk[i].ref_cnt == 0u) {
      blk[i] = {u16(i), 1u, ph, tier, 0u}; return i;
    }
    return -1;
  }
  bool share(u16 id) { if (id >= 16u || !blk[id].ref_cnt) return false; ++blk[id].ref_cnt; return true; }
  bool release(u16 id) { if (id >= 16u || !blk[id].ref_cnt) return false; --blk[id].ref_cnt; return true; }
};
inline u32 paged_blocks_needed(u32 seq_len, u16 block_sz=16u) {
  return block_sz ? ((seq_len + u32(block_sz) - 1u) / u32(block_sz)) : 0u;
}
// D19P23-P25: KV tier promote/demote & Ring-Attention balanced sequence shard
inline bool kv_tier_promote_needed(u8 cur_tier, u16 hits, u16 thresh=3u) { return cur_tier > 0u && hits >= thresh; }
inline bool kv_tier_evict_to_sd(u8 cur_tier, u32 idle_ms, u32 cap_ms) { return cur_tier < 2u && idle_ms >= cap_ms; }
inline bool ring_attn_shard_range(u32 total_toks, u8 rank, u8 world, u32& start, u32& len) {
  if (!world || rank >= world) return false;
  u32 base = total_toks / world, rem = total_toks % world;
  start = u32(rank) * base + (u32(rank) < rem ? u32(rank) : rem);
  len = base + (u32(rank) < rem ? 1u : 0u);
  return true;
}
// D19P26-P30: Hierarchical summary depth, prefix reuse, TTFT est, Anuvritti carry & compaction gain
inline u8 hierarchical_summary_levels(u32 total_toks, u32 leaf_sz, u8 fanout) {
  if (!total_toks || !leaf_sz || fanout < 2u) return 1u;
  u32 nodes = (total_toks + leaf_sz - 1u) / leaf_sz; u8 lvls = 1u;
  while (nodes > 1u) { nodes = (nodes + fanout - 1u) / fanout; ++lvls; }
  return lvls;
}
inline float ctx_prefix_reuse_ratio(u32 shared, u32 total) { return total ? float(shared) / float(total) : 0.f; }
inline float ctx_prefill_ms_est(u32 uncached_toks, float tok_per_sec) {
  return tok_per_sec > 1e-3f ? (float(uncached_toks) * 1000.f / tok_per_sec) : 0.f;
}
inline u32 ctx_anuvritti_carry_mask(u32 prev_m, u32 cur_m, u32 pin_m) { return (prev_m & cur_m) | pin_m; }
inline u32 ctx_compaction_gain_bytes(u32 before_t, u32 after_t, u32 bpt) {
  return before_t > after_t ? ((before_t - after_t) * bpt) : 0u;
}
} // namespace tr::d19
