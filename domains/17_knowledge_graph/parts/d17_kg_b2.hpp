#pragma once
#include <cstdint>
#include "d17_kg_b1.hpp"
namespace tr::d17 {
// D17P31-P33: Bridge score, local clustering coeff & schema domain/range check
inline float kg_bridge_score(u8 deg_u, u8 deg_v, u8 shared_tri) {
  return float(u32(deg_u) + u32(deg_v)) / float(1u + u32(shared_tri) * 2u);
}
inline float kg_clustering_coeff(const u16 adj_mask[16], u8 u) {
  u16 nbrs = adj_mask[u]; u8 k = kg_pop16(nbrs);
  if (k < 2u) return 0.f;
  u32 links = 0u;
  for (u8 a=0; a<16u; ++a) if (nbrs & u16(1u << a))
    links += kg_pop16(u16(adj_mask[a] & nbrs));
  return float(links) / float(u32(k) * u32(k - 1u));
}
inline bool kg_relation_domain_range_ok(u16 st, u16 dt, u16 exp_s, u16 exp_d) {
  return (exp_s == 0u || st == exp_s) && (exp_d == 0u || dt == exp_d);
}
// D17P34-P36: Noisy-OR provenance fusion, temporal overlap & modularity gain check
inline u16 kg_provenance_merge_conf(u16 c1_pm, u16 c2_pm) {
  u32 inv = (1000u - (c1_pm > 1000u ? 1000u : c1_pm)) * (1000u - (c2_pm > 1000u ? 1000u : c2_pm));
  return u16(1000u - (inv / 1000u));
}
inline u32 kg_temporal_overlap_days(u32 s1, u32 e1, u32 s2, u32 e2) {
  u32 lo = s1 > s2 ? s1 : s2, hi = e1 < e2 ? e1 : e2;
  return hi >= lo ? (hi - lo + 1u) : 0u;
}
inline bool kg_community_modularity_pos(u32 e_in, u32 e_tot, u32 m2) {
  return m2 > 0u && (e_in * m2) > (e_tot * e_tot);
}
// D17P37-P40: Path confidence product, freshness rank, parity digest & D17-B self-check
inline u16 kg_path_conf_product_pm(const u16* confs, u8 len) {
  u32 acc = 1000u;
  for (u8 i=0; i<len; ++i) acc = (acc * (confs[i] > 1000u ? 1000u : confs[i])) / 1000u;
  return u16(acc);
}
inline float kg_freshness_priority(u16 conf_pm, u32 age_hours) {
  return (float(conf_pm) / 1000.f) / (1.f + float(age_hours) / 168.f);
}
inline u32 kg_b_parity_checksum(u32 th, u64 bf) {
  return th ^ u32(bf & 0xFFFFFFFFull) ^ u32(bf >> 32);
}
inline bool kg_b_self_check() {
  CsrGraph8 g{}; g.n = 3u; g.m = 2u;
  g.row_ptr[0]=0u; g.row_ptr[1]=1u; g.row_ptr[2]=2u; g.row_ptr[3]=2u;
  g.col_idx[0]=1u; g.weight[0]=4u; g.col_idx[1]=2u; g.weight[1]=5u;
  u64 bf = 0ull; u32 th = kg_triple_hash(1u, 2u, 3u); kg_bloom64_add(bf, th);
  return csr_dijkstra_dist(g, 0u, 2u) == 9u && kg_bloom64_might_have(bf, th) &&
         kg_vyapti_strength(10u, 10u, 0u) > 0.99f && kg_vyapti_strength(10u, 10u, 1u) == 0.f &&
         kg_provenance_merge_conf(800u, 500u) == 900u;
}
} // namespace tr::d17
