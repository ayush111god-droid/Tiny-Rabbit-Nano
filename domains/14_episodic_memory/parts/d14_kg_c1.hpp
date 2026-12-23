#pragma once
#include <cstdint>
namespace tr::d14 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D14P41: Navya-Nyaya Panchavayava (5-member syllogism proof verifier)
struct NyayaPanchavayava {
  bool pratijna=false, hetu=false, udaharana=false, upanaya=false, nigamana=false;
  bool valid_proof() const { return pratijna && hetu && udaharana && upanaya && nigamana; }
};
// D14P42: Jaina Syadvada 7-fold conditional truth bitmask
enum SyadvadaBit : u8 {
  SYAD_ASTI=1, SYAD_NASTI=2, SYAD_BOTH=4, SYAD_AVAKTAVYA=8,
  SYAD_ASTI_AVAK=16, SYAD_NASTI_AVAK=32, SYAD_ALL_AVAK=64
};
inline bool syadvada_nonempty(u8 mask) { return (mask & 0x7Fu) != 0u; }
// D14P43-P44: 16-node label propagation step & triangle counter
inline u8 kg_label_prop_node(u16 nb_mask, const u8 lbl[16], u8 cur_lbl) {
  u8 cnt[16]{}; u8 best=cur_lbl, best_c=0;
  for (u8 v=0;v<16;++v) if (nb_mask & (1u<<v)) {
    u8 l = lbl[v] & 15u; ++cnt[l];
    if (cnt[l] > best_c) { best_c=cnt[l]; best=l; }
  }
  return best;
}
inline u32 kg_triangle_count16(const u16 undir[16], u8 n) {
  u32 tri=0;
  for (u8 a=0; a<n && a<16u; ++a)
    for (u8 b=u8(a+1u); b<n && b<16u; ++b) if (undir[a] & (1u<<b)) {
      u16 common = u16(undir[a] & undir[b]);
      for (u8 c=u8(b+1u); c<n && c<16u; ++c) if (common & (1u<<c)) ++tri;
    }
  return tri;
}
// D14P45-P50: CSR degree, subgraph edge count, path rank, ontology rule, edge key & hub
inline u32 kg_csr_deg(const u32* row_ptr, u32 u) { return row_ptr[u+1u] - row_ptr[u]; }
inline u32 kg_subgraph_edges16(const u16 adj[16], u16 sub_mask) {
  u32 e=0;
  for (u8 u=0;u<16;++u) if (sub_mask & (1u<<u)) {
    u16 m = u16(adj[u] & sub_mask);
    while (m) { m &= u16(m - 1u); ++e; }
  }
  return e;
}
inline float kg_path_rank_score(float conf_prod, u8 hops) {
  return conf_prod / (1.f + 0.35f * float(hops));
}
struct KgOntologyRule {
  u8 dom_mask=0xFF, rng_mask=0xFF;
  bool check(u8 src_type, u8 dst_type) const {
    return ((dom_mask & (1u<<(src_type&7u))) != 0u) && ((rng_mask & (1u<<(dst_type&7u))) != 0u);
  }
};
inline u32 kg_edge_key32(u16 src, u16 dst) { return (u32(src) << 16u) | u32(dst); }
inline bool kg_is_hub(u32 deg_in, u32 deg_out, u32 hub_k=6u) { return (deg_in + deg_out) >= hub_k; }
} // namespace tr::d14
