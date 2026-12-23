#include <cstdio>
#include <cmath>
#include "d14_kg_b2.hpp"
using namespace tr::d14;

int main() {
  int pass = 0;
  const float h[2]={1.f,2.f}, r[2]={1.f,0.f}, t[2]={2.f,2.f};
  if (std::fabs(transe_score_l1(h, r, t, 2u)) < 1e-4f &&
      std::fabs(distmult_score(h, r, t, 2u) - 2.f) < 1e-4f) ++pass;

  u16 adj[16]{}; adj[0]=u16(1u<<1); adj[1]=u16(1u<<2); adj[2]=u16(1u<<3);
  if (kg_shortest_path_len16(adj, 0, 3) == 3 && kg_shortest_path_len16(adj, 3, 0) == -1) ++pass;

  const int8_t par[16]={-1,0,0,1,2,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
  if (kg_is_ancestor(par, 3, 0) && !kg_is_ancestor(par, 3, 2) && kg_lca_node(par, 3, 4) == 0) ++pass;

  if (detect_hetvabhasa(false, false, false, false) == NyayaFallacy::ASIDDHA &&
      detect_hetvabhasa(true, false, false, true) == NyayaFallacy::BADHITA &&
      detect_hetvabhasa(true, false, false, false) == NyayaFallacy::NONE) ++pass;

  u16 c_adj[16]{}; c_adj[0]=u16(1u<<1); c_adj[1]=u16(1u<<2);
  kg_causal_do_cut(c_adj, 1u);
  if (c_adj[0] == 0u && c_adj[1] == u16(1u<<2)) ++pass;

  u16 uadj[16]{}; uadj[0]=u16((1u<<2)|(1u<<3)); uadj[1]=u16(1u<<2); uadj[2]=u16((1u<<0)|(1u<<1)); uadj[3]=u16(1u<<0);
  if (kg_adamic_adar16(uadj, 0, 1) > 0.f && kg_edge_symmetric(uadj, 0, 2) && sizeof(KgHyperedge4) == 24u) ++pass;

  const u16 confs[4]={10000, 25000, 30000, 5000};
  if (sizeof(KgProvenance) == 12u && kg_count_above_conf(confs, 4u, 20000u) == 2u) ++pass;

  u16 comp_adj[16]{}; comp_adj[0]=u16(1u<<1); comp_adj[1]=u16(1u<<0); comp_adj[2]=u16(1u<<3); comp_adj[3]=u16(1u<<2);
  u16 cyc[16]{}; cyc[0]=u16(1u<<1); cyc[1]=u16(1u<<0);
  if (kg_connected_comp16(comp_adj, 4u) == 2u && kg_is_dag16(adj, 4u) && !kg_is_dag16(cyc, 2u)) ++pass;

  if (std::fabs(kg_entity_merge_score(true, 0.6f) - 0.8f) < 1e-4f &&
      kg_horn_fire_q15(16384u, 32767u, 16384u) == 8192u &&
      std::fabs(kg_bridge_ratio(2u, 10u) - 0.2f) < 1e-4f && kg_density_pm(6u, 4u) == 500u) ++pass;

  if (kg_b_self_check()) ++pass;

  std::printf("Phase 041 (D14-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
