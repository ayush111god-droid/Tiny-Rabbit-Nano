#pragma once
#include <cstdint>
namespace tr::d13 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D13P41-P42: Catuskoti 4-valued epistemic belief state & merger
enum class Catuskoti : u8 { TRUE=0, FALSE=1, BOTH=2, NEITHER=3 };
inline Catuskoti catuskoti_merge(Catuskoti a, Catuskoti b) {
  if (a == Catuskoti::NEITHER) return b;
  if (b == Catuskoti::NEITHER) return a;
  return (a == b) ? a : Catuskoti::BOTH;
}
// D13P43-P45: Dream-cycle consolidation, cross-device sync watermark & export filter
inline u32 dream_promote_count(const float* surprise, u32 n, float thresh=0.7f) {
  u32 c=0; for (u32 i=0;i<n;++i) if (surprise[i] >= thresh) ++c; return c;
}
struct MagSyncWatermark {
  u32 esp32_seq=0, termux_seq=0, pc_seq=0;
  bool needs_sync() const { return esp32_seq != termux_seq || termux_seq != pc_seq; }
  void align_all(u32 s) { esp32_seq = termux_seq = pc_seq = s; }
};
inline bool mag_allow_device_sync(u8 privacy_tier) { return privacy_tier <= 1u; }
// D13P46-P47: 8-slot identity anchor pins & pin-aware strength decay sweep
struct MagAnchorPin8 {
  u32 ids[8]{}; u8 cnt=0;
  bool pin(u32 id) {
    for (u8 i=0;i<cnt;++i) if (ids[i]==id) return true;
    if (cnt>=8u) return false;
    ids[cnt++]=id; return true;
  }
  bool is_pinned(u32 id) const { for (u8 i=0;i<cnt;++i) if (ids[i]==id) return true; return false; }
};
inline void mag_decay_sweep(u16* strength, u32 n, u32 pin_mask, u32 keep_pm=900u) {
  for (u32 i=0;i<n;++i) {
    if (i < 32u && (pin_mask & (1u << i))) continue;
    strength[i] = u16((u32(strength[i]) * keep_pm) / 1000u);
  }
}
// D13P48-P50: Plane diversity penalty, recall cooldown & per-plane atom cap
inline float mag_diversity_penalty(float score, u8 same_plane_cnt) {
  return score / (1.f + 0.25f * float(same_plane_cnt));
}
inline bool mag_cooldown_ok(u32 cur_turn, u32 last_turn, u32 min_gap=3u) {
  return cur_turn >= last_turn + min_gap;
}
inline bool mag_plane_cap_ok(u32 cur_atoms, u32 max_atoms) { return cur_atoms < max_atoms; }
} // namespace tr::d13
