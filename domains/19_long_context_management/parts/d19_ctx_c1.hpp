#pragma once
#include <cstdint>
#include "d19_ctx_a2.hpp"
#include "d19_ctx_b2.hpp"
namespace tr::d19 {
// D19P41-P43: MemGPT virtual context page table, KV quant ratio & Quest block-sparse gate
struct CtxVirtualPage { u32 page_id=0, tok_off=0; u16 tok_len=0; u8 resident=0, dirty=0; };
struct VirtualCtxMap8 {
  CtxVirtualPage pg[8]{}; u8 count=0; u32 faults=0;
  bool map_page(u32 pid, u32 off, u16 len, bool res) {
    if (count >= 8u) return false;
    pg[count++] = {pid, off, len, u8(res ? 1u : 0u), 0u};
    if (!res) ++faults;
    return true;
  }
  int evict_clean_idx() {
    for (u8 i=0; i<count; ++i) if (pg[i].resident && !pg[i].dirty) { pg[i].resident = 0u; return int(i); }
    return -1;
  }
};
inline float ctx_kv_quant_savings_ratio(u8 orig_bits, u8 quant_bits) {
  return quant_bits ? (float(orig_bits) / float(quant_bits)) : 0.f;
}
inline bool ctx_sparse_block_keep(float block_max_attn, float thresh) { return block_max_attn >= thresh; }
// D19P44-P47: ESP32 4MB PSRAM + 512KB SHILPA strip guard, Ghanapatha check & offload
inline bool ctx_esp32_psram_fits(u32 kv_bytes, u32 strip_res=524288u, u32 psram_tot=4194304u) {
  return (kv_bytes + strip_res) <= psram_tot;
}
inline bool ctx_ghanapatha_summary_ok(u32 orig_key_mask, u32 sum_key_mask) {
  return (orig_key_mask & sum_key_mask) == orig_key_mask;
}
inline float ctx_tps_drop_pct(float base_tps, float long_tps) {
  if (base_tps <= 1e-4f || long_tps >= base_tps) return 0.f;
  return ((base_tps - long_tps) / base_tps) * 100.f;
}
inline bool ctx_auto_offload_needed(u32 kv_bytes, u32 ram_limit) { return kv_bytes > ram_limit; }
// D19P48-P50: Multi-turn goal anchor, emergency trim to 65% & contiguous RoPE remap
inline u8 ctx_pop32(u32 x) { u8 c=0u; while (x) { x &= (x - 1u); ++c; } return c; }
inline float ctx_goal_anchor_score(u32 init_goal_mask, u32 cur_ctx_mask) {
  u8 g = ctx_pop32(init_goal_mask);
  return g ? float(ctx_pop32(init_goal_mask & cur_ctx_mask)) / float(g) : 1.f;
}
inline u32 ctx_emergency_trim_target(u32 used_toks, u32 max_ctx) {
  u32 safe = u32((u64(max_ctx) * 650ull) / 1000ull);
  return used_toks > safe ? (used_toks - safe) : 0u;
}
inline u32 ctx_rope_pos_remap(u32 old_pos, u32 evicted_prefix) {
  return old_pos > evicted_prefix ? (old_pos - evicted_prefix) : 0u;
}
} // namespace tr::d19
