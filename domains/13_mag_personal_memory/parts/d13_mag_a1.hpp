#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d13 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D13P01: 10-Plane Infinite Memory Fabric enum
enum class MemoryPlane : u8 {
  WORKING=0, EPISODIC=1, SEMANTIC=2, PROCEDURAL=3, MAG=4,
  CAG=5, RAG=6, GRAPH=7, AUDIT=8, COLD_ARCHIVE=9
};
inline bool plane_is_persistent(MemoryPlane p) { return p != MemoryPlane::WORKING; }
// D13P02-P03: Titans (NeurIPS 2025) momentum surprise gate & adaptive forget
struct TitansSurpriseGate {
  float momentum=0.f, eta=0.8f, theta=0.25f, thresh=0.3f;
  bool update(float grad_err) {
    momentum = eta * momentum + theta * grad_err;
    return std::fabs(momentum) >= thresh;
  }
};
inline float titans_forget_blend(float prev_m, float surprise, float alpha=0.1f) {
  float a = alpha<0.f ? 0.f : (alpha>1.f ? 1.f : alpha);
  return (1.f - a) * prev_m + surprise;
}
// D13P04-P05: 24B personal memory atom & Ebbinghaus retention curve
struct MagAtom {
  u32 atom_id=0, key_h=0, val_h=0, last_ts=0;
  u16 strength_q15=32767, hits=0; u8 plane=0, flags=0;
};
inline float ebbinghaus_retention(float dt_days, float stability_days) {
  if (dt_days <= 0.f) return 1.f;
  float s = stability_days > 0.1f ? stability_days : 0.1f;
  return std::exp(-dt_days / s);
}
// D13P06-P07: 8-slot Working Memory ring & Episodic chain link
struct MagWorkingRing8 {
  u32 ids[8]{}; u8 wr=0, cnt=0;
  void push(u32 id) { ids[wr++&7u]=id; if (cnt<8u) ++cnt; }
  bool contains(u32 id) const { for (u8 i=0;i<cnt;++i) if (ids[i]==id) return true; return false; }
};
struct MagEpisodicLink { u32 prev_id=0, curr_id=0, next_id=0, ts_sec=0; };
// D13P08-P10: Salience scorer, privacy tier guard & consolidation trigger
inline float mag_salience(float surprise, float user_explicit, float recency) {
  return 0.5f * surprise + 0.3f * user_explicit + 0.2f * recency;
}
enum class PrivacyTier : u8 { PUBLIC=0, PERSONAL=1, LOCAL_ONLY=2, VAULT_LOCKED=3 };
inline bool mag_can_export_cloud(PrivacyTier t) { return t == PrivacyTier::PUBLIC; }
inline bool mag_should_consolidate(u8 working_used, u32 idle_sec) {
  return working_used >= 6u || idle_sec >= 120u;
}
} // namespace tr::d13
