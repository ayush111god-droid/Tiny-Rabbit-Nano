#pragma once
#include <cstdint>
#include <cstddef>
#include "d04_spec_c1.hpp"
namespace tr::d04 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D04P51: Fallback guard
struct SpecFallbackGuard {
  u8 zeros=0, cool=0, max_z=3, cool_n=4;
  bool active() const { return !cool; }
  void on_step(u8 a) {
    if (cool) { --cool; return; }
    if (!a) { if (++zeros>=max_z) { cool=cool_n; zeros=0; } } else zeros=0;
  }
};
// D04P52-P53: Matcher & entropy gate
struct BatchMatchResult { u8 acc; u32 next_tok; };
inline BatchMatchResult match_draft_batch(const u32* d, const u32* t, u8 k, u32 bon) {
  for (u8 i=0; i<k; ++i) if (d[i]!=t[i]) return {i, t[i]};
  return {k, bon};
}
inline u8 entropy_gated_depth(u8 k, float h, float mh) { return h>=mh?0:(h>=.7f*mh?u8(k/2):k); }
// D04P54-P55: Evictor & quota
inline u32 select_evict_slot(const u16* h, const u16* a, u32 n) {
  u32 b=0; float bs=1e9f;
  for (u32 i=0; i<n; ++i) { float s=float(h[i]+1)/float(a[i]+1); if (s<bs) { bs=s; b=i; } }
  return b;
}
struct SpecQuotaAccountant {
  u64 drafted=0, accepted=0, calls=0;
  void record(u8 k, u8 a) { drafted+=k; accepted+=a; ++calls; }
  float accept_ratio() const { return drafted?float(accepted)/float(drafted):0.f; }
};
// D04P56-P57: PRNG & health
struct ReplayRng {
  u32 s=0x9E3779B9u;
  void seed(u32 v) { s=v?v:0x9E3779B9u; }
  u32 next_u32() { u32 x=s; x^=x<<13; x^=x>>17; x^=x<<5; return s=x; }
};
enum class SpecHealth : u8 { OK, THROTTLED, COOLDOWN, OOM_BLOCK, VOCAB_MISMATCH };
inline SpecHealth check_spec_health(bool al, bool ram, bool gd, u8 ek, u8 bk) {
  return !al?SpecHealth::VOCAB_MISMATCH:(!ram?SpecHealth::OOM_BLOCK:(!gd?SpecHealth::COOLDOWN:(ek<bk?SpecHealth::THROTTLED:SpecHealth::OK)));
}
// D04P58-P60: Benches & lock
inline float bench_residual_dist_1k() {
  const float p[4]={.5f,.3f,.15f,.05f}, q[4]={.2f,.4f,.25f,.15f};
  float a=0.f; for (int i=0;i<1000;++i) a+=compute_residual_dist(p,q,4).z; return a;
}
inline u64 bench_parallel_match_1k() {
  const u32 d[4]={10,20,30,40}, t[4]={10,20,99,40};
  SpecQuotaAccountant qa; for (int i=0;i<1000;++i) qa.record(4, match_draft_batch(d,t,4,50).acc);
  return qa.accepted;
}
inline u32 domain04_full_lock() { return (bench_residual_dist_1k()>299.f && bench_parallel_match_1k()==2000)?60:0; }
} // namespace tr::d04
