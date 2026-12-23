#include <cstdio>
#include <cmath>
#include "d17_kg_b2.hpp"
using namespace tr::d17;

int main() {
  int pass = 0;
  CsrGraph8 g{}; g.n = 4u; g.m = 4u;
  g.row_ptr[0]=0; g.row_ptr[1]=2; g.row_ptr[2]=3; g.row_ptr[3]=4; g.row_ptr[4]=4;
  g.col_idx[0]=1; g.weight[0]=2; g.col_idx[1]=2; g.weight[1]=10;
  g.col_idx[2]=2; g.weight[2]=3; g.col_idx[3]=3; g.weight[3]=4;
  if (csr_edge_weight(g, 0u, 1u) == 2u && csr_dijkstra_dist(g, 0u, 3u) == 9u) ++pass;

  const float adj[4][4] = {{0,1,1,0},{0,0,1,0},{0,0,0,1},{1,0,0,0}};
  float pr[4]{}; kg_personalized_pr4(adj, 0u, 12u, pr);
  if (pr[0] > 0.25f && pr[2] > 0.1f && std::fabs(pr[0]+pr[1]+pr[2]+pr[3]-1.f) < 1e-2f) ++pass;

  u16 am[16]{}; am[0]=0b0110u; am[1]=0b0101u; am[2]=0b1011u; am[3]=0b0100u;
  if (kg_subgraph_k_hop_mask(am, 0u, 1u) == 0b0111u &&
      kg_subgraph_k_hop_mask(am, 0u, 2u) == 0b1111u) ++pass;

  if (kg_link_adamic_adar(am, 0u, 3u) > 0.5f &&
      std::fabs(kg_clustering_coeff(am, 0u) - 1.f) < 1e-4f) ++pass;

  const u32 keys[2] = {111u, 222u}, ids[2] = {7u, 9u};
  u64 bf = 0ull; u32 th = kg_triple_hash(7u, 3u, 9u); kg_bloom64_add(bf, th);
  if (kg_entity_alias_resolve(222u, keys, ids, 2u) == 9u && kg_bloom64_might_have(bf, th)) ++pass;

  if (std::fabs(kg_vyapti_strength(8u, 10u, 0u) - 0.8f) < 1e-4f &&
      kg_vyapti_strength(8u, 10u, 1u) == 0.f) ++pass;

  if (kg_bridge_score(4u, 4u, 0u) > kg_bridge_score(4u, 4u, 2u) &&
      kg_relation_domain_range_ok(2u, 5u, 2u, 5u) && !kg_relation_domain_range_ok(2u, 4u, 2u, 5u)) ++pass;

  if (kg_provenance_merge_conf(800u, 500u) == 900u &&
      kg_temporal_overlap_days(10u, 20u, 15u, 25u) == 6u &&
      kg_temporal_overlap_days(10u, 12u, 15u, 25u) == 0u) ++pass;

  const u16 pc[2] = {900u, 800u};
  if (kg_community_modularity_pos(6u, 5u, 10u) && kg_path_conf_product_pm(pc, 2u) == 720u &&
      kg_freshness_priority(900u, 0u) > kg_freshness_priority(900u, 168u) &&
      kg_b_parity_checksum(th, bf) != 0u) ++pass;

  if (kg_b_self_check()) ++pass;

  std::printf("Phase 050 (D17-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
