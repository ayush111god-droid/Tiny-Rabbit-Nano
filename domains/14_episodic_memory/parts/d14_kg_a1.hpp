#pragma once
#include <cstdint>
namespace tr::d14 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D14P01-P02: 16B KG triple & 16-triple fixed zero-heap graph store
struct KgTriple { u32 subj=0, pred=0, obj=0; u16 conf_q15=32767, flags=0; };
struct KgStore16 {
  KgTriple e[16]{}; u8 cnt=0;
  bool add(u32 s, u32 p, u32 o, u16 conf=32767u) {
    for (u8 i=0;i<cnt;++i) if (e[i].subj==s && e[i].pred==p && e[i].obj==o) { e[i].conf_q15=conf; return true; }
    if (cnt>=16u) return false;
    e[cnt++]={s,p,o,conf,0u}; return true;
  }
  bool exists(u32 s, u32 p, u32 o) const {
    for (u8 i=0;i<cnt;++i) if (e[i].subj==s && e[i].pred==p && e[i].obj==o) return true;
    return false;
  }
  u8 count_by_subj(u32 s) const {
    u8 c=0; for (u8 i=0;i<cnt;++i) if (e[i].subj==s) ++c; return c;
  }
};
// D14P03-P04: 2-hop transitive inference & Navya-Nyaya Vyapti syllogism
inline bool kg_transitive_2hop(const KgStore16& g, u32 a, u32 rel, u32 c) {
  if (g.exists(a, rel, c)) return true;
  for (u8 i=0;i<g.cnt;++i) {
    if (g.e[i].subj==a && g.e[i].pred==rel && g.exists(g.e[i].obj, rel, c)) return true;
  }
  return false;
}
inline bool nyaya_vyapti_infer(bool paksa_has_hetu, bool hetu_implies_sadhya, bool has_vyabhicara) {
  return paksa_has_hetu && hetu_implies_sadhya && !has_vyabhicara;
}
// D14P05-P10: Entity types, degrees, common neighbors, Q15 path conf & inverse pred
enum class KgEntityType : u8 { PERSON=0, DEVICE=1, CONCEPT=2, PLACE=3, EVENT=4, RULE=5 };
inline bool kg_type_allowed(KgEntityType t, u8 allowed_mask) { return (allowed_mask & (1u << (u8(t)&7u))) != 0u; }
inline u8 kg_degree_out(const KgStore16& g, u32 n) { u8 c=0; for (u8 i=0;i<g.cnt;++i) if (g.e[i].subj==n) ++c; return c; }
inline u8 kg_degree_in(const KgStore16& g, u32 n) { u8 c=0; for (u8 i=0;i<g.cnt;++i) if (g.e[i].obj==n) ++c; return c; }
inline u8 kg_common_neighbors(const KgStore16& g, u32 a, u32 b) {
  u8 c=0;
  for (u8 i=0;i<g.cnt;++i) if (g.e[i].subj==a) {
    u32 nb = g.e[i].obj;
    for (u8 j=0;j<g.cnt;++j) if (g.e[j].subj==b && g.e[j].obj==nb) { ++c; break; }
  }
  return c;
}
inline u16 kg_path_conf_q15(u16 c1, u16 c2) { return u16((u32(c1) * u32(c2)) >> 15u); }
inline u32 kg_inverse_pred(u32 pred_id) { return pred_id ^ 1u; }
} // namespace tr::d14
