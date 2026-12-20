#pragma once
#include <cstdint>
namespace tr::d12 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D12P01-P03: 16B CAG slot metadata, 64-bit token prefix hash & LCP
struct CagSlotMeta { u32 corpus_h=0; u16 tok_len=0, layers=0; u32 lru_tick=0; u16 flags=0, pad=0; };
inline u64 prefix_hash_tokens(const u32* toks, u32 n) {
  u64 h=14695981039346656037ull;
  for (u32 i=0;i<n;++i) { h^=u64(toks[i]); h*=1099511628211ull; }
  return h;
}
inline u32 longest_common_prefix(const u32* a, u32 na, const u32* b, u32 nb) {
  u32 lim = na < nb ? na : nb, i = 0;
  while (i < lim && a[i] == b[i]) ++i;
  return i;
}
// D12P04 & D12P09: 8-slot pinned-aware LRU CAG prefix table
struct CagPrefixTable8 {
  u64 keys[8]{}; u32 tick[8]{}; u8 ok[8]{}, pin[8]{}; u32 clock=0, hits=0, misses=0;
  int find_hit(u64 k) {
    for (int i=0;i<8;++i) if (ok[i] && keys[i]==k) { tick[i]=++clock; ++hits; return i; }
    ++misses; return -1;
  }
  int put(u64 k, bool pinned=false) {
    int slot=-1;
    for (int i=0;i<8;++i) if (!ok[i]) { slot=i; break; }
    if (slot<0) {
      u32 best_t=0xFFFFFFFFu;
      for (int i=0;i<8;++i) if (!pin[i] && tick[i]<best_t) { best_t=tick[i]; slot=i; }
      if (slot<0) return -1;
    }
    keys[slot]=k; tick[slot]=++clock; ok[slot]=1u; pin[slot]=pinned?1u:0u; return slot;
  }
};
// D12P05-P08 & D12P10: KV bytes, RAM fit, warmup plan, TTFT speedup & TTL
inline u64 cag_kv_bytes(u32 layers, u32 kv_heads, u32 head_dim, u32 seq_len, u32 elem_b=2u) {
  return 2ull * layers * kv_heads * head_dim * seq_len * elem_b;
}
inline bool cag_fits_ram(u64 kv_b, u64 free_ram_b, u64 headroom_b=131072ull) {
  return free_ram_b > headroom_b && kv_b <= (free_ram_b - headroom_b);
}
struct CagWarmupPlan { u32 chunks=0, est_ms=0; };
inline CagWarmupPlan plan_cag_warmup(u32 toks, u32 chunk_toks, u32 ms_per_chunk) {
  if (!toks || !chunk_toks) return {};
  u32 c = (toks + chunk_toks - 1u) / chunk_toks;
  return {c, c * ms_per_chunk};
}
inline float cag_ttft_speedup(u32 cached_toks, u32 query_toks) {
  u32 q = query_toks ? query_toks : 1u;
  return float(cached_toks + q) / float(q);
}
inline bool cag_ttl_fresh(u64 now_s, u64 loaded_s, u64 ttl_s) {
  return now_s >= loaded_s && (now_s - loaded_s) <= ttl_s;
}
} // namespace tr::d12
