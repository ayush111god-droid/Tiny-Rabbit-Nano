#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d17 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D17P01-P03: Typed entity, temporal edge & validity-interval check
struct EntityNode { u32 id=0, name_hash=0; u16 type_id=0, degree=0; u8 active=0, pinned=0; };
struct TemporalEdge { u32 src=0, dst=0, t_start=0, t_end=0; u16 rel_id=0, conf_pm=1000; u8 active=0; };
inline bool edge_active_at(const TemporalEdge& e, u32 t) {
  return e.active && t >= e.t_start && (e.t_end == 0u || t <= e.t_end);
}
// D17P04-P06: 16-node / 32-edge temporal typed KG & active-object query
struct KgGraph16 {
  EntityNode nodes[16]{}; u8 n_nodes=0;
  TemporalEdge edges[32]{}; u8 n_edges=0;
  bool add_entity(u32 id, u32 nh, u16 tid, u8 pin=0u) {
    for (u8 i=0; i<n_nodes; ++i) if (nodes[i].id == id) { nodes[i]={id,nh,tid,nodes[i].degree,1u,pin}; return true; }
    if (n_nodes >= 16u) return false;
    nodes[n_nodes++] = {id, nh, tid, 0u, 1u, pin}; return true;
  }
  bool add_edge(u32 s, u32 d, u16 rel, u16 conf_pm, u32 ts, u32 te=0u) {
    if (n_edges >= 32u) return false;
    edges[n_edges++] = {s, d, ts, te, rel, conf_pm, 1u};
    for (u8 i=0; i<n_nodes; ++i) if (nodes[i].id == s || nodes[i].id == d) ++nodes[i].degree;
    return true;
  }
  int find_entity(u32 id) const {
    for (u8 i=0; i<n_nodes; ++i) if (nodes[i].active && nodes[i].id == id) return int(i);
    return -1;
  }
};
inline u16 kg_out_degree_at(const KgGraph16& g, u32 src, u32 t) {
  u16 c = 0u;
  for (u8 i=0; i<g.n_edges; ++i) if (g.edges[i].src == src && edge_active_at(g.edges[i], t)) ++c;
  return c;
}
inline u32 kg_query_object(const KgGraph16& g, u32 src, u16 rel, u32 t) {
  u32 best_d = 0u; u16 best_c = 0u;
  for (u8 i=0; i<g.n_edges; ++i) {
    const auto& e = g.edges[i];
    if (e.src == src && e.rel_id == rel && edge_active_at(e, t) && e.conf_pm >= best_c) {
      best_c = e.conf_pm; best_d = e.dst;
    }
  }
  return best_d;
}
// D17P07-P10: Canonical entity hash, inverse relation, symmetry & temporal decay
inline u32 kg_canonical_hash(const char* name) {
  u32 h = 2166136261u;
  if (!name) return h;
  for (; *name; ++name) {
    u8 c = u8(*name);
    if (c == ' ' || c == '_' || c == '-') continue;
    if (c >= 'A' && c <= 'Z') c = u8(c + 32u);
    h ^= c; h *= 16777619u;
  }
  return h;
}
inline u16 kg_rel_inverse(u16 rel_id) { return u16(rel_id ^ 1u); }
inline bool kg_symmetric_edge_exists(const KgGraph16& g, u32 a, u32 b, u16 rel, u32 t) {
  for (u8 i=0; i<g.n_edges; ++i) {
    const auto& e = g.edges[i];
    if (e.rel_id == rel && edge_active_at(e, t) &&
        ((e.src == a && e.dst == b) || (e.src == b && e.dst == a))) return true;
  }
  return false;
}
inline u16 kg_confidence_decay(u16 conf_pm, u32 age_days, u32 half_life=90u) {
  float f = float(conf_pm) * std::exp(-0.69314718f * float(age_days) / float(half_life ? half_life : 1u));
  return u16(f + 0.5f);
}
} // namespace tr::d17
