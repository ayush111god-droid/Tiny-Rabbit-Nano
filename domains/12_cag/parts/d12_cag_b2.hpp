#pragma once
#include <cstdint>
#include <cmath>
#include "d12_cag_b1.hpp"
namespace tr::d12 {
// D12P31: Adaptive PURE_CAG / HYBRID_CAG_RAG / PURE_RAG mode selector
enum class CagMode : u8 { PURE_CAG=0, HYBRID_CAG_RAG=1, PURE_RAG=2 };
inline CagMode select_cag_mode(u32 corpus_toks, u32 cag_cap, u32 dynamic_rate_pm) {
  if (corpus_toks <= cag_cap && dynamic_rate_pm < 100u) return CagMode::PURE_CAG;
  return (corpus_toks <= cag_cap * 4u) ? CagMode::HYBRID_CAG_RAG : CagMode::PURE_RAG;
}
// D12P32-P33: Model signature compatibility & microSD write endurance throttle
struct ModelSigCompat {
  u32 arch_h=0; u16 layers=0, kv_heads=0, head_dim=0, pad=0;
  bool matches(const ModelSigCompat& o) const {
    return arch_h==o.arch_h && layers==o.layers && kv_heads==o.kv_heads && head_dim==o.head_dim;
  }
};
struct CagWriteThrottle {
  u64 last_ms=0, min_gap_ms=5000;
  bool allow(u64 now_ms) {
    if (last_ms==0ull || now_ms >= last_ms + min_gap_ms) { last_ms=now_ms; return true; }
    return false;
  }
};
// D12P34-P37: Pad trim, attention-sink guard, hotness decay & warm ratio
inline u32 cag_trim_pad_toks(const u32* toks, u32 n, u32 pad_id=0u) {
  while (n > 0u && toks[n-1u] == pad_id) --n;
  return n;
}
inline u32 cag_truncate_keep_sinks(u32 total_toks, u32 cap_toks, u32 sink_toks=4u) {
  if (total_toks <= cap_toks) return total_toks;
  return cap_toks > sink_toks ? cap_toks : sink_toks;
}
inline u32 cag_decay_hotness(u32 freq) { return (freq * 7u) / 8u; }
inline u32 cag_warm_ratio_pm(u32 warm_toks, u32 total_toks) {
  if (!total_toks) return 0u;
  u32 w = warm_toks > total_toks ? total_toks : warm_toks;
  return (w * 1000u) / total_toks;
}
// D12P38-P39: Error fallback classifier & per-domain CAG RAM quota guard
enum class CagErr : u8 { OK=0, CRC_FAIL=1, SIG_MISMATCH=2, OOM=3, EXPIRED=4 };
inline bool cag_can_fallback_prefill(CagErr e) { return e != CagErr::OOM; }
struct CagQuotaGuard {
  u32 cap_kb=4096, used_kb=0;
  bool reserve(u32 kb) { if (used_kb+kb>cap_kb) return false; used_kb+=kb; return true; }
  void release(u32 kb) { used_kb = used_kb>kb ? used_kb-kb : 0u; }
  u32 avail_kb() const { return cap_kb>=used_kb ? cap_kb-used_kb : 0u; }
};
// D12P40: Domain 12-B self-check
inline bool cag_b_self_check() {
  RadixPrefixTree16 rt; int r0 = rt.insert(-1, 11u); int r1 = rt.insert(int8_t(r0), 22u);
  const float x[2]={2.f, -1.f}; int8_t q[2]{}; float y[2]{};
  float sc = cag_quantize_kv_i8(x, q, 2u); cag_dequant_kv_i8(q, y, 2u, sc);
  ModelSigCompat s1{0x123u, 12, 4, 64, 0}, s2{0x123u, 12, 4, 64, 0};
  return r0>=0 && r1>=0 && std::fabs(y[0]-2.f)<0.05f &&
         tenant_prefix_key(1u, 99ull) != tenant_prefix_key(2u, 99ull) && s1.matches(s2);
}
} // namespace tr::d12
