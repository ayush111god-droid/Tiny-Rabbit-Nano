#pragma once
#include <cstdint>
#include <cmath>
#include "d19_ctx_a1.hpp"
namespace tr::d19 {
// D19P11-P12: Context segment & 8-segment rolling window manager
struct CtxSegment { u32 seg_id=0; u16 tokens=0, epoch=0; float salience=0.f; u8 pinned=0, active=0; };
struct CtxWindow8 {
  CtxSegment segs[8]{}; u8 count=0;
  bool push(const CtxSegment& s) {
    if (count < 8u) { segs[count++] = s; return true; }
    int vic = evict_lowest_idx();
    if (vic < 0) return false;
    segs[vic] = s; return true;
  }
  u32 total_tokens() const {
    u32 t = 0u; for (u8 i=0; i<count; ++i) if (segs[i].active) t += segs[i].tokens;
    return t;
  }
  int evict_lowest_idx() const {
    int best = -1; float low = 1e9f;
    for (u8 i=0; i<count; ++i) {
      if (!segs[i].active || segs[i].pinned) continue;
      if (best < 0 || segs[i].salience < low) { low = segs[i].salience; best = int(i); }
    }
    return best;
  }
};
// D19P13-P15: U-shaped needle attention curve & exact KV RAM footprint / max seq
inline float ctx_needle_attention_curve(float rel_pos_01) {
  float d = (rel_pos_01 - 0.5f) * 2.f;
  return 0.4f + 0.6f * (d * d);
}
inline u64 ctx_kv_ram_bytes(u32 seq_len, u16 layers, u16 kv_dim, u8 bpe) {
  return 2ull * u64(seq_len) * u64(layers) * u64(kv_dim) * u64(bpe);
}
inline u32 ctx_max_seq_for_ram(u64 ram_bytes, u16 layers, u16 kv_dim, u8 bpe) {
  u64 per_tok = 2ull * u64(layers) * u64(kv_dim) * u64(bpe);
  return per_tok ? u32(ram_bytes / per_tok) : 0u;
}
// D19P16-P20: Pin eligibility, Kalachakra epoch decay, split check, "TRLC" header & self-check
inline bool ctx_turn_pin_eligible(bool has_goal, bool has_decision, u16 tokens) {
  return (has_goal || has_decision) && tokens > 0u && tokens <= 512u;
}
inline float ctx_kalachakra_age_weight(u16 cur_ep, u16 seg_ep, float half_life=10.f) {
  u32 diff = cur_ep > seg_ep ? u32(cur_ep - seg_ep) : 0u;
  return std::exp(-0.69314718f * float(diff) / (half_life > 1.f ? half_life : 1.f));
}
inline bool ctx_split_point_ok(u32 pos, u32 min_c, u32 max_c) { return pos >= min_c && pos <= max_c; }
struct CtxHeaderA { u32 magic, ver, seg_count, checksum; };
inline CtxHeaderA make_ctx_header(u32 segs) {
  return CtxHeaderA{0x434C5254u, 1u, segs, segs ^ 0x3C6EF372u};
}
inline bool ctx_a_self_check() {
  CtxBudget b{8192u, 512u, 512u, 1024u};
  CtxWindow8 w; w.push({1u, 200u, 1u, 0.9f, 1u, 1u}); w.push({2u, 300u, 2u, 0.2f, 0u, 1u});
  return ctx_available_for_history(b) == 6144u && streaming_keep_token(2u, 1000u, 4u, 64u) &&
         !streaming_keep_token(50u, 1000u, 4u, 64u) && w.evict_lowest_idx() == 1 &&
         make_ctx_header(2u).magic == 0x434C5254u;
}
} // namespace tr::d19
