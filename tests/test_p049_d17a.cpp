#include <cstdio>
#include <cmath>
#include "d17_kg_a2.hpp"
using namespace tr::d17;

int main() {
  int pass = 0;
  if (kg_canonical_hash("Tiny_Rabbit") == kg_canonical_hash("tiny rabbit") &&
      kg_rel_inverse(4u) == 5u && kg_rel_inverse(5u) == 4u) ++pass;

  KgGraph16 g;
  g.add_entity(1u, kg_canonical_hash("A"), 1u);
  g.add_entity(2u, kg_canonical_hash("B"), 1u);
  g.add_entity(3u, kg_canonical_hash("C"), 1u);
  g.add_edge(1u, 2u, 2u, 800u, 100u, 200u);
  g.add_edge(1u, 3u, 2u, 950u, 150u, 0u);
  if (kg_query_object(g, 1u, 2u, 120u) == 2u && kg_query_object(g, 1u, 2u, 180u) == 3u &&
      kg_out_degree_at(g, 1u, 180u) == 2u) ++pass;

  if (kg_symmetric_edge_exists(g, 2u, 1u, 2u, 150u) && !kg_symmetric_edge_exists(g, 2u, 1u, 2u, 250u)) ++pass;

  if (kg_confidence_decay(1000u, 90u, 90u) >= 499u && kg_confidence_decay(1000u, 90u, 90u) <= 501u) ++pass;

  KgGraph16 g2;
  g2.add_edge(10u, 20u, 6u, 900u, 1u, 0u);
  g2.add_edge(20u, 30u, 6u, 900u, 1u, 0u);
  if (sambandha_is_transitive(SAMAVAYA) && !sambandha_is_transitive(SAMYOGA) &&
      kg_infer_2hop(g2, 10u, 6u, 5u) == 30u) ++pass;

  if (kg_common_neighbors(0b1101u, 0b1011u) == 2u &&
      std::fabs(kg_jaccard_neighbors(0b1101u, 0b1011u) - 0.5f) < 1e-4f) ++pass;

  const u16 par[4] = {0u, 0u, 1u, 2u};
  if (kg_type_subtype_of(3u, 0u, par, 4u) && !kg_type_subtype_of(1u, 3u, par, 4u)) ++pass;

  TemporalEdge e1{1u, 2u, 10u, 50u, 4u, 900u, 1u};
  TemporalEdge e2{1u, 3u, 40u, 80u, 4u, 900u, 1u};
  TemporalEdge e3{1u, 3u, 60u, 90u, 4u, 900u, 1u};
  if (kg_edge_conflict(e1, e2) && !kg_edge_conflict(e1, e3)) ++pass;

  if (kg_prune_expired(g, 250u) == 1u && kg_entity_centrality_pm(3u, 6u) == 500u) ++pass;

  if (kg_a_self_check()) ++pass;

  std::printf("Phase 049 (D17-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
