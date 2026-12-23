#include <cstdio>
#include <cmath>
#include "d17_kg_c2.hpp"
using namespace tr::d17;

int main() {
  int pass = 0;
  KgWalRing8 wal; wal.append({1u, 2u, 900u, 10u, 20u, 1u});
  u32 h1 = kg_wal_checksum(wal);
  wal.append({1u, 3u, 850u, 20u, 30u, 2u});
  if (h1 != kg_wal_checksum(wal) && wal.count == 2u) ++pass;

  u8 par[4] = {0u, 1u, 2u, 3u};
  kg_uf_union(par, 0u, 1u); kg_uf_union(par, 1u, 2u);
  if (kg_uf_find(par, 0u) == kg_uf_find(par, 2u) && kg_uf_find(par, 0u) != kg_uf_find(par, 3u)) ++pass;

  u16 dag[16]{}; dag[0]=0b010u; dag[1]=0b100u;
  u16 cyc[16]{}; cyc[0]=0b010u; cyc[1]=0b001u;
  if (kg_is_acyclic_kahn(dag, 3u) && !kg_is_acyclic_kahn(cyc, 2u)) ++pass;

  const float h[3]={1.f,0.f,1.f}, r[3]={0.f,1.f,0.f}, t[3]={1.f,1.f,1.f};
  if (kg_transe_dist_l1(h, r, t, 3u) < 1e-4f && std::fabs(kg_distmult_score(h, t, t, 3u) - 2.f) < 1e-4f) ++pass;

  if (kg_catuskoti_truth(true, false) == 1u && kg_catuskoti_truth(true, true) == 3u &&
      kg_pramana_source_weight_pm(0u) == 1000u && kg_pramana_source_weight_pm(1u) == 920u) ++pass;

  if (kg_subgraph_budget_ok(100u, 200u, 8192u) && !kg_subgraph_budget_ok(100u, 200u, 1024u) &&
      kg_entity_merge_degree(5u, 4u, 2u) == 7u) ++pass;

  if (kg_shard_route(42u, 4u) < 4u && kg_delta_sync_needed(1u, 2u, 5u, 6u) &&
      !kg_delta_sync_needed(1u, 2u, 6u, 5u)) ++pass;

  TemporalEdge es[3] = {
    {1u,2u,1u,0u,1u,900u,1u}, {1u,3u,1u,0u,1u,400u,1u}, {1u,4u,1u,50u,1u,950u,1u}
  };
  if (kg_fact_evict_idx(es, 3u, 10u) == 1 && kg_fact_evict_idx(es, 3u, 60u) == 2) ++pass;

  if (std::fabs(kg_query_expansion_gain(2u, 6u, 2u) - 2.f) < 1e-4f &&
      kg_hetvabhasa_self_loop(5u, 5u, false) && !kg_hetvabhasa_self_loop(5u, 5u, true) &&
      kg_commit_gate(true, true, true) && !kg_commit_gate(false, true, true)) ++pass;

  if (domain17_full_lock()) ++pass;

  std::printf("Phase 051 (D17-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
