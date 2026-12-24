#pragma once
#include <cstdint>
#include "g01_teacher_roster.hpp"
namespace tr::gluttony {
// Phase 101 (G02): Pramana Corpus Filter, Hetvabhasa Stripping & Titans Surprise Gate
struct DistillSample {
  u8 teacher_id=0, hetvabhasa_mask=0; u16 pramana_pm=0, surprise_pm=0, token_len=0;
  u32 content_hash=0;
};
struct DedupFilter16 {
  u32 hashes[16]{}; u8 count=0u;
  bool seen(u32 h) const {
    for (u8 i = 0u; i < count; ++i) if (hashes[i] == h) return true;
    return false;
  }
  bool insert(u32 h) {
    if (h == 0u || seen(h) || count >= 16u) return false;
    hashes[count++] = h; return true;
  }
};
enum class FilterDecision : u8 {
  KEEP=0, DROP_BAD_META=1, DROP_FALLACY=2, DROP_LOW_PRAMANA=3, DROP_LOW_SURPRISE=4, DROP_DUPLICATE=5
};
struct CorpusStats {
  u32 seen=0u, kept=0u, drop_dup=0u, drop_purity=0u, drop_surprise=0u;
  u16 keep_rate_pm() const { return seen ? u16((u64(kept) * 1000ULL) / u64(seen)) : 0u; }
};
inline FilterDecision filter_distill_sample(const DistillSample& s, DedupFilter16& dedup,
                                            CorpusStats& st, u16 min_surprise_pm) {
  ++st.seen;
  if (s.teacher_id < 1u || s.teacher_id > TEACHER_COUNT || s.content_hash == 0u ||
      s.token_len < 8u || s.token_len > 8192u) { ++st.drop_purity; return FilterDecision::DROP_BAD_META; }
  if (s.hetvabhasa_mask != 0u) { ++st.drop_purity; return FilterDecision::DROP_FALLACY; }
  if (s.pramana_pm < 850u) { ++st.drop_purity; return FilterDecision::DROP_LOW_PRAMANA; }
  if (s.surprise_pm < min_surprise_pm) { ++st.drop_surprise; return FilterDecision::DROP_LOW_SURPRISE; }
  if (dedup.seen(s.content_hash)) { ++st.drop_dup; return FilterDecision::DROP_DUPLICATE; }
  dedup.insert(s.content_hash); ++st.kept;
  return FilterDecision::KEEP;
}
inline bool g02_self_check() {
  DedupFilter16 d; CorpusStats st;
  DistillSample s{1u, 0u, 920u, 400u, 128u, 0xCAFEu};
  return filter_distill_sample(s, d, st, 250u) == FilterDecision::KEEP &&
         filter_distill_sample(s, d, st, 250u) == FilterDecision::DROP_DUPLICATE &&
         st.kept == 1u && st.drop_dup == 1u && st.keep_rate_pm() == 500u;
}
} // namespace tr::gluttony
