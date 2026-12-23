#pragma once
#include <cstdint>
#include <cmath>
#include "d17_kg_a2.hpp"
#include "d17_kg_b2.hpp"
namespace tr::d17 {
// D17P41-P42: 8-entry crash-safe WAL ring & FNV-1a checksum
struct KgWalRecord { u8 op=0; u16 rel_id=0, conf_pm=0; u32 src=0, dst=0, epoch=0; };
struct KgWalRing8 {
  KgWalRecord rec[8]{}; u8 count=0;
  bool append(const KgWalRecord& r) { if (count >= 8u) return false; rec[count++] = r; return true; }
};
inline u32 kg_wal_checksum(const KgWalRing8& wal) {
  u32 h = 2166136261u;
  for (u8 i=0; i<wal.count; ++i) {
    h ^= u32(wal.rec[i].op) ^ (u32(wal.rec[i].rel_id) << 8); h *= 16777619u;
    h ^= wal.rec[i].src ^ wal.rec[i].dst ^ wal.rec[i].epoch; h *= 16777619u;
  }
  return h;
}
// D17P43-P44: Union-Find connected components & Kahn DAG acyclicity check
inline u8 kg_uf_find(u8* par, u8 x) { while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; } return x; }
inline void kg_uf_union(u8* par, u8 a, u8 b) { u8 ra=kg_uf_find(par,a), rb=kg_uf_find(par,b); if (ra!=rb) par[rb]=ra; }
inline bool kg_is_acyclic_kahn(const u16 adj_mask[16], u8 n) {
  u8 indeg[16]{};
  for (u8 u=0; u<n; ++u)
    for (u8 v=0; v<n; ++v) if (adj_mask[u] & u16(1u << v)) ++indeg[v];
  u8 q[16]{}, qh=0, qt=0, vis=0;
  for (u8 i=0; i<n; ++i) if (indeg[i] == 0u) q[qt++] = i;
  while (qh < qt) {
    u8 u = q[qh++]; ++vis;
    for (u8 v=0; v<n; ++v) if (adj_mask[u] & u16(1u << v))
      if (--indeg[v] == 0u) q[qt++] = v;
  }
  return vis == n;
}
// D17P45-P46: TransE L1 distance & DistMult bilinear link score
inline float kg_transe_dist_l1(const float* h, const float* r, const float* t, u8 dim) {
  float s = 0.f; for (u8 i=0; i<dim; ++i) s += std::fabs(h[i] + r[i] - t[i]); return s;
}
inline float kg_distmult_score(const float* h, const float* r, const float* t, u8 dim) {
  float s = 0.f; for (u8 i=0; i<dim; ++i) s += h[i] * r[i] * t[i]; return s;
}
// D17P47-P50: Catuskoti truth, Pramana trust, RAM budget & merged entity degree
inline u8 kg_catuskoti_truth(bool affirms, bool denies) {
  return u8((affirms ? 1u : 0u) | (denies ? 2u : 0u));
}
inline u16 kg_pramana_source_weight_pm(u8 kind) {
  if (kind == 0u) return 1000u;
  if (kind == 1u) return 920u;
  if (kind == 2u) return 850u;
  return 500u;
}
inline bool kg_subgraph_budget_ok(u32 nodes, u32 edges, u32 ram_cap) {
  return (nodes * 16u + edges * 24u) <= ram_cap;
}
inline u16 kg_entity_merge_degree(u16 deg_a, u16 deg_b, u16 shared) {
  u32 s = u32(deg_a) + u32(deg_b); return u16(s > shared ? (s - shared) : 0u);
}
} // namespace tr::d17
