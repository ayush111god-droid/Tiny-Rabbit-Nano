#pragma once
#include <cstdint>
#include "d17_kg_a1.hpp"
namespace tr::d17 {
// D17P11-P12: Navya-Nyaya Sambandha transitivity & 2-hop temporal inference
enum SambandhaType : u8 { SAMYOGA=0, SAMAVAYA=1, SVARUPA=2, KARYA_KARANA=3 };
inline bool sambandha_is_transitive(u8 st) { return st == SAMAVAYA || st == KARYA_KARANA; }
inline u32 kg_infer_2hop(const KgGraph16& g, u32 src, u16 rel, u32 t) {
  for (u8 i=0; i<g.n_edges; ++i) {
    const auto& e1 = g.edges[i];
    if (e1.src != src || e1.rel_id != rel || !edge_active_at(e1, t)) continue;
    for (u8 j=0; j<g.n_edges; ++j) {
      const auto& e2 = g.edges[j];
      if (e2.src == e1.dst && e2.rel_id == rel && e2.dst != src && edge_active_at(e2, t))
        return e2.dst;
    }
  }
  return 0u;
}
// D17P13-P15: Neighborhood Jaccard/overlap & ontology is-a walk
inline u8 kg_popcnt32(u32 x) { u8 c=0u; while (x) { x &= (x - 1u); ++c; } return c; }
inline u8 kg_common_neighbors(u32 mask_a, u32 mask_b) { return kg_popcnt32(mask_a & mask_b); }
inline float kg_jaccard_neighbors(u32 mask_a, u32 mask_b) {
  u8 uni = kg_popcnt32(mask_a | mask_b);
  return uni ? float(kg_popcnt32(mask_a & mask_b)) / float(uni) : 0.f;
}
inline bool kg_type_subtype_of(u16 child, u16 parent, const u16* parent_of, u16 max_types) {
  u16 cur = child;
  for (u16 step=0; step<max_types; ++step) {
    if (cur == parent) return true;
    if (cur >= max_types || parent_of[cur] == cur) return false;
    cur = parent_of[cur];
  }
  return false;
}
// D17P16-P20: Functional conflict, expiry pruning, centrality, "TRGK" header & self-check
inline bool kg_edge_conflict(const TemporalEdge& a, const TemporalEdge& b) {
  if (!a.active || !b.active || a.src != b.src || a.rel_id != b.rel_id || a.dst == b.dst) return false;
  u32 a_end = a.t_end ? a.t_end : 0xFFFFFFFFu, b_end = b.t_end ? b.t_end : 0xFFFFFFFFu;
  return (a.t_start <= b_end) && (b.t_start <= a_end);
}
inline u8 kg_prune_expired(KgGraph16& g, u32 now_t) {
  u8 pruned = 0u;
  for (u8 i=0; i<g.n_edges; ++i)
    if (g.edges[i].active && g.edges[i].t_end != 0u && g.edges[i].t_end < now_t) {
      g.edges[i].active = 0u; ++pruned;
    }
  return pruned;
}
inline u16 kg_entity_centrality_pm(u16 deg, u16 max_deg) {
  return max_deg ? u16((u32(deg) * 1000u) / u32(max_deg)) : 0u;
}
struct KgHeaderA { u32 magic, ver, edge_count, checksum; };
inline KgHeaderA make_kg_header(u32 edges) {
  return KgHeaderA{0x4B475254u, 1u, edges, edges ^ 0x517CC1B7u};
}
inline bool kg_a_self_check() {
  KgGraph16 g;
  g.add_entity(1u, kg_canonical_hash("Tiny Rabbit"), 1u);
  g.add_entity(2u, kg_canonical_hash("ESP32"), 2u);
  g.add_entity(3u, kg_canonical_hash("PSRAM"), 2u);
  g.add_edge(1u, 2u, 4u, 950u, 10u, 0u);
  g.add_edge(2u, 3u, 4u, 900u, 10u, 0u);
  return kg_query_object(g, 1u, 4u, 20u) == 2u && kg_infer_2hop(g, 1u, 4u, 20u) == 3u &&
         make_kg_header(2u).magic == 0x4B475254u;
}
} // namespace tr::d17
