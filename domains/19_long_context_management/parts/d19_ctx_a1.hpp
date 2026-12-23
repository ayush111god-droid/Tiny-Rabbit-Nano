#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d19 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D19P01-P03: Context token budget, utilization permille & compaction trigger
struct CtxBudget { u32 max_ctx=8192, sys_toks=512, pinned_toks=512, reserve_out=1024; };
inline u32 ctx_available_for_history(const CtxBudget& b) {
  u32 fixed = b.sys_toks + b.pinned_toks + b.reserve_out;
  return b.max_ctx > fixed ? (b.max_ctx - fixed) : 0u;
}
inline u16 ctx_utilization_pm(u32 used_toks, u32 max_ctx) {
  if (!max_ctx) return 1000u;
  u64 pm = (u64(used_toks) * 1000ull) / u64(max_ctx);
  return u16(pm > 1000ull ? 1000ull : pm);
}
inline bool ctx_needs_compaction(u32 used_toks, u32 max_ctx, u16 trigger_pm=800u) {
  return ctx_utilization_pm(used_toks, max_ctx) >= trigger_pm;
}
// D19P04-P07: StreamingLLM sink+window, RoPE NTK base, YaRN ramp & H2O heavy-hitter
inline bool streaming_keep_token(u32 pos, u32 total_len, u32 sink_n, u32 win_n) {
  if (pos < sink_n) return true;
  return (total_len <= win_n) || (pos >= total_len - win_n);
}
inline float rope_ntk_base(float base_theta, float scale, u32 dim) {
  float expn = (dim > 2u) ? (float(dim) / float(dim - 2u)) : 1.f;
  return base_theta * std::pow(scale > 1.f ? scale : 1.f, expn);
}
inline float yarn_ramp_factor(float ratio, float alpha=1.f, float beta=32.f) {
  if (beta <= alpha) return 0.f;
  float v = (ratio - alpha) / (beta - alpha);
  return v <= 0.f ? 0.f : (v >= 1.f ? 1.f : v);
}
inline bool h2o_heavy_hitter_keep(float attn_mass, float thresh, bool is_sink, bool is_recent) {
  return is_sink || is_recent || (attn_mass >= thresh);
}
// D19P08-P10: Overlapping chunk count, Panini sutra compaction ratio & salience score
inline u32 ctx_chunk_overlap_count(u32 total_toks, u32 chunk_sz, u32 overlap) {
  if (!total_toks || !chunk_sz) return 0u;
  if (total_toks <= chunk_sz) return 1u;
  u32 step = chunk_sz > overlap ? (chunk_sz - overlap) : 1u;
  return 1u + (total_toks - chunk_sz + step - 1u) / step;
}
inline float panini_sutra_compaction_ratio(u32 raw_toks, u32 sutra_toks) {
  return sutra_toks ? (float(raw_toks) / float(sutra_toks)) : 0.f;
}
inline float ctx_salience_score(float attn_sum, u32 age_turns, bool has_entity) {
  return (attn_sum + (has_entity ? 0.25f : 0.f)) / (1.f + 0.1f * float(age_turns));
}
} // namespace tr::d19
