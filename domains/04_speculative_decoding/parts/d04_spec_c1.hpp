#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::d04 {
// D04P41: Lossless residual p'(x)=max(0,p-q)/Z
struct ResidualDist { float p[16]; float z; uint32_t n; };
inline ResidualDist compute_residual_dist(const float* p, const float* q, uint32_t n) {
  ResidualDist r{}; r.n = n > 16u ? 16u : n;
  for (uint32_t i = 0; i < r.n; ++i) { float d = p[i]-q[i]; r.p[i] = d>0.f?d:0.f; r.z += r.p[i]; }
  if (r.z > 1e-7f) { float inv = 1.f/r.z; for (uint32_t i = 0; i < r.n; ++i) r.p[i] *= inv; }
  return r;
}
// D04P42: EWMA draft/verify latency & speedup
struct DraftLatencyTracker {
  float d_us=120.f, v_us=1000.f, acc=2.f;
  void update(float d, float v, float a) { d_us=.8f*d_us+.2f*d; v_us=.8f*v_us+.2f*v; acc=.8f*acc+.2f*a; }
  float speedup(uint32_t k) const { return (1.f+acc)/(1.f+(float(k)*d_us)/(v_us+1.f)); }
};
// D04P43-P44: Thermal throttle & RAM gate
inline uint8_t thermal_spec_depth(uint8_t k, float tc, uint32_t mw) {
  return (tc>=82.f||mw<250u)?0u:((tc>=72.f||mw<500u)?uint8_t(k/2u):k);
}
inline bool ram_budget_allows_spec(size_t fb, uint8_t k, size_t pt) { return fb >= size_t(k)*pt+4096u; }
// D04P45-P47: Multi-drafter bandit, conf stop, vocab align
struct MultiDrafterScore {
  float s[3]={.4f,.5f,.45f};
  void record(uint8_t id, float r) { if (id<3u) s[id]=.75f*s[id]+.25f*r; }
  uint8_t best() const { uint8_t b=s[1]>s[0]?1u:0u; return s[2]>s[b]?2u:b; }
};
inline bool draft_confidence_stop(float mp, float thr) { return mp < thr; }
inline bool vocab_aligned(uint64_t h1, uint64_t h2, uint32_t e1, uint32_t e2) { return h1==h2 && e1==e2; }
// D04P48-P50: Rollback journal, wire packet & CRC16
struct RollbackEntry { uint32_t step; uint8_t acc, rej; uint32_t kv; };
struct SpecRollbackJournal {
  RollbackEntry ring[8]{}; uint32_t head=0u;
  void push(uint32_t s, uint8_t a, uint8_t r, uint32_t kv) { ring[head++&7u]={s,a,r,kv}; }
};
struct CrossDeviceDraftPacket { uint16_t magic=0x5452u, seq=0u; uint8_t len=0u, flg=0u; uint16_t crc=0u; };
inline uint16_t spec_crc16_ccitt(const uint8_t* d, size_t n) {
  uint16_t c=0xFFFFu;
  for (size_t i=0; i<n; ++i) {
    c ^= uint16_t(d[i])<<8u;
    for (int b=0; b<8; ++b) c=(c&0x8000u)?uint16_t((c<<1u)^0x1021u):uint16_t(c<<1u);
  }
  return c;
}
} // namespace tr::d04
