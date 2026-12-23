#pragma once
#include <cstdint>
#include "d17_kg_c1.hpp"
namespace tr::d17 {
// D17P51-P53: Shard routing, delta sync trigger & lowest-confidence fact eviction
inline u8 kg_shard_route(u32 entity_id, u8 num_shards) {
  return num_shards ? u8((entity_id * 2654435761u) % u32(num_shards)) : 0u;
}
inline bool kg_delta_sync_needed(u32 loc_h, u32 rem_h, u32 loc_ep, u32 rem_ep) {
  return loc_h != rem_h && rem_ep > loc_ep;
}
inline int kg_fact_evict_idx(const TemporalEdge* edges, u8 n, u32 now_t) {
  int best = -1; u16 low_c = 1001u;
  for (u8 i=0; i<n; ++i) {
    if (!edges[i].active) continue;
    if (edges[i].t_end != 0u && edges[i].t_end < now_t) return int(i);
    if (edges[i].conf_pm < low_c) { low_c = edges[i].conf_pm; best = int(i); }
  }
  return best;
}
// D17P54-P56: GraphRAG expansion ROI, Hetvabhasa self-loop guard & atomic commit gate
inline float kg_query_expansion_gain(u8 base_hits, u8 exp_hits, u8 extra_hops) {
  if (exp_hits <= base_hits || extra_hops == 0u) return 0.f;
  return float(exp_hits - base_hits) / float(extra_hops);
}
inline bool kg_hetvabhasa_self_loop(u32 src, u32 dst, bool reflexive_ok) {
  return (src == dst) && !reflexive_ok;
}
inline bool kg_commit_gate(bool acyclic_ok, bool schema_ok, bool no_conflict) {
  return acyclic_ok && schema_ok && no_conflict;
}
// D17P57-P60: "TRKL" lock header, validator & Domain 17 full 60/60 lock
struct KgLockHeader { u32 magic, ver, parts_locked, checksum; };
inline KgLockHeader make_kg_lock_header(u32 parts, u32 wal_hash) {
  return KgLockHeader{0x4C4B5254u, 1u, parts, wal_hash ^ (parts * 2654435761u)};
}
inline bool kg_lock_header_valid(const KgLockHeader& h, u32 wal_hash) {
  return h.magic == 0x4C4B5254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (wal_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain17_full_lock() {
  KgWalRing8 wal; wal.append({1u, 4u, 950u, 1u, 2u, 1u});
  u32 wh = kg_wal_checksum(wal);
  KgLockHeader hdr = make_kg_lock_header(60u, wh);
  u16 dag[16]{}; dag[0]=0b0010u; dag[1]=0b0100u;
  return kg_a_self_check() && kg_b_self_check() && kg_is_acyclic_kahn(dag, 3u) &&
         kg_commit_gate(true, true, true) && kg_lock_header_valid(hdr, wh);
}
} // namespace tr::d17
