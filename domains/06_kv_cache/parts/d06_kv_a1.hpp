#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::d06 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D06P01: KV geometry
struct KvConfig { u16 layers, kv_heads, head_dim, blk_toks; u8 elem_bytes; };
inline u64 kv_bytes_per_token(const KvConfig& c) { return u64(c.layers)*c.kv_heads*c.head_dim*2ull*c.elem_bytes; }
inline u64 kv_bytes_per_block(const KvConfig& c) { return kv_bytes_per_token(c)*c.blk_toks; }
// D06P02 & D06P04: 32-block pool + refcounts + CoW
struct KvBlockPool32 {
  u32 used_mask=0; u8 ref[32]{};
  int alloc() {
    for (u32 i=0;i<32;++i) if (!(used_mask&(1u<<i))) { used_mask|=(1u<<i); ref[i]=1; return int(i); }
    return -1;
  }
  void inc_ref(u32 id) { if (id<32 && ref[id]<255) ++ref[id]; }
  void dec_ref(u32 id) { if (id<32 && ref[id] && !--ref[id]) used_mask &= ~(1u<<id); }
  bool cow_needed(u32 id) const { return id<32 && ref[id]>1; }
  u32 free_count() const { u32 c=0; for (u32 i=0;i<32;++i) if (!(used_mask&(1u<<i))) ++c; return c; }
};
// D06P03 & D06P08: Page table & rollback
struct KvAddr { u16 phys_blk, slot; };
struct KvPageTable {
  u16 phys[32]{}; u16 n_blks=0, blk_toks=16; u32 seq_len=0;
  KvAddr resolve(u32 p) const { return {phys[p/blk_toks], u16(p%blk_toks)}; }
  void truncate(u32 nl, KvBlockPool32& pool) {
    if (nl>=seq_len) return;
    u16 keep=u16((nl+blk_toks-1u)/blk_toks);
    while (n_blks>keep) pool.dec_ref(phys[--n_blks]);
    seq_len=nl;
  }
};
// D06P05-P07: Sink mapper & Radix prefix cache
inline u32 map_sink_slot(u32 p, u32 sink, u32 cap) { return (p<sink||cap<=sink)?(p%(cap?cap:1u)):(sink+((p-sink)%(cap-sink))); }
inline u64 kv_prefix_hash64(const u32* t, u32 n) {
  u64 h=14695981039346656037ull; for (u32 i=0;i<n;++i) { h^=u64(t[i]); h*=1099511628211ull; } return h;
}
struct KvPrefixCache8 {
  u64 key[8]{}; u16 blk[8]{}; u8 valid[8]{}; u8 next=0;
  void put(u64 h, u16 b) { u8 s=next++&7u; key[s]=h; blk[s]=b; valid[s]=1; }
  int find(u64 h) const { for (int i=0;i<8;++i) if (valid[i]&&key[i]==h) return int(blk[i]); return -1; }
};
// D06P09-P10: Pressure & max context
inline float kv_memory_pressure(const KvBlockPool32& p) { return float(32u-p.free_count())/32.f; }
inline u32 kv_max_tokens_for_ram(u64 rb, const KvConfig& c) { u64 b=kv_bytes_per_token(c); return b?u32(rb/b):0u; }
} // namespace tr::d06
