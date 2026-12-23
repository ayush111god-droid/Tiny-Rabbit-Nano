#pragma once
#include <cstdint>
#include "d14_kg_a1.hpp"
namespace tr::d14 {
// D14P11-P13: 32-node 2-hop reachability mask, irreflexive check & 64B triple hash
inline u32 kg_reach_2hop_mask(const KgStore16& g, u8 start) {
  u32 m = (start < 32u) ? (1u << start) : 0u;
  for (int hop=0; hop<2; ++hop) {
    u32 nxt = m;
    for (u8 i=0;i<g.cnt;++i) {
      if (g.e[i].subj<32u && g.e[i].obj<32u && (m & (1u<<g.e[i].subj))) nxt |= (1u<<g.e[i].obj);
    }
    m = nxt;
  }
  return m;
}
inline bool kg_irreflexive_ok(u32 subj, u32 obj, bool strict_hierarchy) {
  return !strict_hierarchy || (subj != obj);
}
inline u64 kg_triple_hash(u32 s, u32 p, u32 o) {
  u64 h=14695981039346656037ull;
  u32 v[3]={s,p,o};
  for (int i=0;i<3;++i) { h^=u64(v[i]); h*=1099511628211ull; }
  return h;
}
// D14P14: 4-node single-step damped PageRank
inline void kg_pagerank_step4(const u8 adj[4][4], const float r_in[4], float r_out[4], float d=0.85f) {
  float out_deg[4]{};
  for (int i=0;i<4;++i) for (int j=0;j<4;++j) out_deg[i] += float(adj[i][j] ? 1 : 0);
  for (int j=0;j<4;++j) {
    float s=0.f;
    for (int i=0;i<4;++i) if (adj[i][j] && out_deg[i]>0.f) s += r_in[i] / out_deg[i];
    r_out[j] = (1.f - d) * 0.25f + d * s;
  }
}
// D14P15-P18: Temporal edge validity, functional conflict, Jaccard links & stats
inline bool kg_temporal_valid(u32 now_ts, u32 valid_from, u32 valid_to) {
  return now_ts >= valid_from && (valid_to == 0u || now_ts <= valid_to);
}
inline bool kg_functional_conflict(const KgTriple& a, const KgTriple& b, bool is_functional) {
  return is_functional && a.subj==b.subj && a.pred==b.pred && a.obj!=b.obj;
}
inline float kg_jaccard_mask32(u32 a, u32 b) {
  u32 u = a | b, inter = a & b;
  if (!u) return 0.f;
  u32 cu=0, ci=0;
  for (int i=0;i<32;++i) { if (u&(1u<<i)) ++cu; if (inter&(1u<<i)) ++ci; }
  return float(ci) / float(cu);
}
struct KgQueryStats { u32 queries=0, hop1=0, hop2=0, nyaya_proofs=0; };
// D14P19-P20: "TRKG" 16B KG vault header & D14-A self-check
struct KgVaultHdr {
  u32 magic=0x474B5254u; u16 ver=1, nodes=0; u32 edges=0, crc=0;
  bool valid() const { return magic==0x474B5254u && ver>=1u; }
};
inline bool kg_a_self_check() {
  KgStore16 g; g.add(1u, 2u, 3u); g.add(3u, 2u, 4u);
  KgVaultHdr hdr; hdr.nodes=4u; hdr.edges=2u;
  return kg_transitive_2hop(g, 1u, 2u, 4u) && nyaya_vyapti_infer(true, true, false) &&
         !nyaya_vyapti_infer(true, true, true) && hdr.valid();
}
} // namespace tr::d14
