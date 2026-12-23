#pragma once
#include <cstdint>
#include "d14_kg_b1.hpp"
namespace tr::d14 {
// D14P31-P32: Edge provenance record & confidence pruning counter
struct KgProvenance { u32 doc_id=0, verified_ts=0; u8 pramana_tier=0, pad[3]{}; };
inline u32 kg_count_above_conf(const u16* confs, u32 n, u16 min_q15) {
  u32 c=0; for (u32 i=0;i<n;++i) if (confs[i] >= min_q15) ++c; return c;
}
// D14P33-P34: Connected components & Kahn's DAG acyclicity check (16 nodes)
inline u8 kg_connected_comp16(const u16 undir_adj[16], u8 n) {
  u16 vis=0; u8 comps=0;
  for (u8 i=0; i<n && i<16u; ++i) if (!(vis & (1u<<i))) {
    ++comps; u16 front = u16(1u<<i); vis |= front;
    while (front) {
      u16 nxt=0;
      for (u8 u=0;u<n && u<16u;++u) if (front & (1u<<u)) nxt |= undir_adj[u];
      nxt = u16(nxt & ~vis); vis |= nxt; front = nxt;
    }
  }
  return comps;
}
inline bool kg_is_dag16(const u16 adj[16], u8 n) {
  u8 indeg[16]{}; u16 rem = u16((1u << (n<16u?n:16u)) - 1u);
  for (u8 u=0; u<n && u<16u; ++u)
    for (u8 v=0; v<n && v<16u; ++v) if (adj[u] & (1u<<v)) ++indeg[v];
  u8 done=0;
  for (u8 step=0; step<n && step<16u; ++step) {
    int pick=-1;
    for (u8 u=0; u<n && u<16u; ++u) if ((rem & (1u<<u)) && indeg[u]==0u) { pick=u; break; }
    if (pick < 0) return false;
    rem &= u16(~(1u<<pick)); ++done;
    for (u8 v=0; v<n && v<16u; ++v) if (adj[pick] & (1u<<v)) --indeg[v];
  }
  return done == (n<16u?n:16u);
}
// D14P35-P39: Entity resolution, Horn rule fire, bridge ratio, diff & density
inline float kg_entity_merge_score(bool name_eq, float neighbor_jacc) {
  return (name_eq ? 0.5f : 0.f) + 0.5f * neighbor_jacc;
}
inline u16 kg_horn_fire_q15(u16 conf_a, u16 conf_b, u16 rule_conf) {
  u16 m = conf_a < conf_b ? conf_a : conf_b;
  return u16((u32(m) * u32(rule_conf)) >> 15u);
}
inline float kg_bridge_ratio(u32 cross_edges, u32 total_edges) {
  return total_edges ? float(cross_edges) / float(total_edges) : 0.f;
}
struct KgDiffSummary { u32 added=0, removed=0, updated=0; };
inline u32 kg_density_pm(u32 edges, u32 nodes) {
  return nodes > 1u ? (edges * 1000u) / (nodes * (nodes - 1u)) : 0u;
}
// D14P40: Domain 14-B self-check
inline bool kg_b_self_check() {
  u16 adj[16]{}; adj[0]=u16(1u<<1); adj[1]=u16(1u<<2);
  const int8_t par[16]={-1,0,1,0,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
  return kg_shortest_path_len16(adj, 0, 2) == 2 && kg_lca_node(par, 2, 3) == 0 &&
         detect_hetvabhasa(true, false, false, false) == NyayaFallacy::NONE && kg_is_dag16(adj, 3u);
}
} // namespace tr::d14
