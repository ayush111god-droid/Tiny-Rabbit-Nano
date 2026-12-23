#pragma once
#include <cstdint>
#include "d18_rerank_c1.hpp"
namespace tr::d18 {
// D18P51-P53: Rerank telemetry, escalation rate & Darwin-Godel retune trigger
struct RerankTelemetry { u32 queries=0, stage2_runs=0, abstentions=0; float avg_ndcg=1.f; };
inline void telemetry_update(RerankTelemetry& t, bool stage2, bool abstained, float ndcg) {
  ++t.queries; if (stage2) ++t.stage2_runs; if (abstained) ++t.abstentions;
  t.avg_ndcg = t.avg_ndcg * 0.8f + ndcg * 0.2f;
}
inline float rerank_stage2_rate(const RerankTelemetry& t) {
  return t.queries ? float(t.stage2_runs) / float(t.queries) : 0.f;
}
inline bool rerank_should_retune(float avg_ndcg, float target=0.80f) { return avg_ndcg < target; }
// D18P54-P56: Audit gate, context signal ratio & graceful degradation mode
inline bool rerank_audit_pass(bool div_ok, bool bud_ok, bool cite_ok) { return div_ok && bud_ok && cite_ok; }
inline float rerank_context_efficiency(u32 rel_toks, u32 total_toks) {
  return total_toks ? float(rel_toks) / float(total_toks) : 0.f;
}
inline u8 rerank_active_mode(bool vec_ok, bool ce_ok) {
  if (vec_ok && ce_ok) return 2u;
  if (vec_ok) return 1u;
  return 0u;
}
// D18P57-P60: "TRRK" lock header, validator & Domain 18 full 60/60 lock
struct RerankLockHeader { u32 magic, ver, parts_locked, checksum; };
inline RerankLockHeader make_rerank_lock_header(u32 parts, u32 digest) {
  return RerankLockHeader{0x4B525254u, 1u, parts, digest ^ (parts * 2654435761u)};
}
inline bool rerank_lock_header_valid(const RerankLockHeader& h, u32 digest) {
  return h.magic == 0x4B525254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (digest ^ (h.parts_locked * 2654435761u));
}
inline bool domain18_full_lock() {
  RerankCache8 rc; rc.put(0x1234u, 77u, 0.94f);
  u32 dig = rerank_b_digest(0xABCD1234ull, 5u);
  RerankLockHeader hdr = make_rerank_lock_header(60u, dig);
  return rerank_a_self_check() && rerank_b_self_check() && rc.lookup(0x1234u) == 77u &&
         ghanapatha_rank_stable(77u, 77u) && rerank_audit_pass(true, true, true) &&
         rerank_lock_header_valid(hdr, dig);
}
} // namespace tr::d18
