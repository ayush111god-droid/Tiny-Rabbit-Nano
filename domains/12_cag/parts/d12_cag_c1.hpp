#pragma once
#include <cstdint>
namespace tr::d12 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D12P41: Static template prefix vs dynamic suffix cacheability
struct TemplateSlotMap {
  u32 static_toks=0, dyn_toks=0;
  u32 cacheable_pm() const { u32 t=static_toks+dyn_toks; return t ? (static_toks*1000u)/t : 0u; }
};
// D12P42-P44: Order-sensitive hash, set signature & 4-doc canonical sorting network
inline u64 multi_doc_order_hash(const u32* ids, u32 n) {
  u64 h=14695981039346656037ull;
  for (u32 i=0;i<n;++i) { h^=u64(ids[i]); h*=1099511628211ull; }
  return h;
}
inline u64 cag_set_sig(const u32* ids, u32 n) {
  u64 xr=0, sm=0;
  for (u32 i=0;i<n;++i) { u64 v=u64(ids[i])*0x9E3779B97F4A7C15ull; xr^=v; sm+=v; }
  return xr ^ (sm << 1u);
}
inline void cag_canonical_sort4(u32 a[4]) {
  auto sw=[](u32& x, u32& y){ if (x>y) { u32 t=x; x=y; y=t; } };
  sw(a[0],a[2]); sw(a[1],a[3]); sw(a[0],a[1]); sw(a[2],a[3]); sw(a[1],a[2]);
}
// D12P45-P47: CoW KV block refcount, prefill latency saved & boot warm-start tier
struct KvBlockCoWRef {
  u16 refs=1;
  void clone() { ++refs; }
  void release() { if (refs) --refs; }
  bool is_shared() const { return refs > 1u; }
};
inline u32 cag_prefill_skip_ms(u32 cached_toks, u32 prefill_tps) {
  return prefill_tps ? (cached_toks * 1000u) / prefill_tps : 0u;
}
enum class WarmTier : u8 { BOOT_PIN=0, HIGH=1, LAZY=2 };
inline WarmTier select_warm_tier(bool is_system, u32 freq) {
  if (is_system) return WarmTier::BOOT_PIN;
  return freq >= 5u ? WarmTier::HIGH : WarmTier::LAZY;
}
// D12P48-P50: Ghanapatha dual-direction hash, session fork & RAM pressure eviction
inline u64 cag_ghanapatha_hash(const u8* d, u32 n) {
  u32 f=2166136261u, r=2166136261u;
  for (u32 i=0;i<n;++i) { f^=d[i]; f*=16777619u; r^=d[n-1u-i]; r*=16777619u; }
  return (u64(f) << 32u) | u64(r);
}
struct CagSessionFork {
  u32 root_id=0; u16 branches=1;
  u16 fork() { return ++branches; }
};
inline u8 cag_pressure_evict_count(u8 ram_used_pct, u8 active_slots) {
  if (ram_used_pct < 75u || !active_slots) return 0u;
  if (ram_used_pct >= 90u) return active_slots > 1u ? u8(active_slots / 2u) : 1u;
  return 1u;
}
} // namespace tr::d12
