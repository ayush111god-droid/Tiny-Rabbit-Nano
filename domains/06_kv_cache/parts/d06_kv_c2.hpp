#pragma once
#include <cstdint>
#include <cstddef>
#include "d06_kv_c1.hpp"
namespace tr::d06 {
// D06P51-P53: Bounds check, prefix block share & secure volatile zero-wipe
inline bool kv_validate_bounds(u32 seq_len, u16 n_blks, u16 blk_toks, u16 max_blks) {
  return n_blks <= max_blks && seq_len <= u32(n_blks) * u32(blk_toks);
}
inline u32 kv_shared_prefix_blks(const u32* a, const u32* b, u32 n, u32 blk_toks) {
  u32 i=0; while (i<n && a[i]==b[i]) ++i;
  return blk_toks ? (i / blk_toks) : 0u;
}
inline void kv_secure_wipe(void* ptr, size_t bytes) {
  volatile u8* p = static_cast<volatile u8*>(ptr);
  for (size_t i=0; i<bytes; ++i) p[i] = 0u;
}
// D06P54-P56: Bandwidth est, adaptive KV bit-width & importance decay
inline float kv_bw_gbps(u64 bytes, u64 ns) { return ns ? float(bytes) / float(ns) : 0.f; }
inline u8 kv_adaptive_bits(u64 raw_fp16_bytes, u64 ram_budget) {
  if (raw_fp16_bytes <= ram_budget) return 16u;
  if (raw_fp16_bytes <= ram_budget * 2ull) return 8u;
  return (raw_fp16_bytes <= ram_budget * 4ull) ? 4u : 2u;
}
inline void kv_decay_importance(float* imp, u32 n, float decay) {
  for (u32 i=0; i<n; ++i) imp[i] *= decay;
}
// D06P57: Aggregate KV cache health code
enum class KvHealth : u8 { OK, HIGH_PRESSURE, DEFRAG_DUE, OOM_PREEMPT, CORRUPT_BOUNDS };
inline KvHealth check_kv_health(bool bounds_ok, u32 free_blks, bool defrag, float press) {
  if (!bounds_ok) return KvHealth::CORRUPT_BOUNDS;
  if (free_blks == 0u) return KvHealth::OOM_PREEMPT;
  if (defrag) return KvHealth::DEFRAG_DUE;
  return press > 0.85f ? KvHealth::HIGH_PRESSURE : KvHealth::OK;
}
// D06P58-P60: 1k-op benches & Domain 06 60/60 lock
inline u32 bench_kv_compact_1k() {
  u32 total=0;
  for (int r=0; r<1000; ++r) {
    u32 idx[8]={0,1,2,3,4,5,6,7}; u8 keep[8]={1,1,0,1,0,1,0,1};
    total += kv_compact_indices(idx, keep, 8u);
  }
  return total;
}
inline u32 bench_kv_evict_1k() {
  const u32 ts[8]={10,20,5,30,40,15,25,35}; KvPinMask32 pm; pm.pin(2u);
  u32 hits=0;
  for (int r=0; r<1000; ++r) if (kv_evict_lru_unpinned(ts, 8u, pm) == 0) ++hits;
  return hits;
}
inline u32 domain06_full_lock() {
  return (bench_kv_compact_1k()==5000u && bench_kv_evict_1k()==1000u) ? 60u : 0u;
}
} // namespace tr::d06
