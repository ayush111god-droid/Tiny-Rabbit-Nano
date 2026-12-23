#include <cstdio>
#include <cmath>
#include "d14_kg_a2.hpp"
using namespace tr::d14;

int main() {
  int pass = 0;
  KgStore16 g; g.add(0u, 2u, 1u); g.add(1u, 2u, 2u); g.add(3u, 2u, 1u);
  if (sizeof(KgTriple) == 16u && g.exists(0u, 2u, 1u) && g.count_by_subj(0u) == 1u) ++pass;

  if (kg_transitive_2hop(g, 0u, 2u, 2u) && !kg_transitive_2hop(g, 2u, 2u, 0u)) ++pass;

  if (nyaya_vyapti_infer(true, true, false) && !nyaya_vyapti_infer(true, true, true) &&
      kg_type_allowed(KgEntityType::DEVICE, 0b0010u)) ++pass;

  if (kg_degree_out(g, 0u) == 1u && kg_degree_in(g, 1u) == 2u &&
      kg_common_neighbors(g, 0u, 3u) == 1u && kg_inverse_pred(2u) == 3u) ++pass;

  if (kg_path_conf_q15(16384u, 16384u) == 8192u) ++pass;

  u32 rm = kg_reach_2hop_mask(g, 0u);
  if ((rm & 0b0111u) == 0b0111u && kg_irreflexive_ok(1u, 2u, true) && !kg_irreflexive_ok(1u, 1u, true) &&
      kg_triple_hash(1, 2, 3) != kg_triple_hash(1, 2, 4)) ++pass;

  const u8 adj[4][4]={{0,1,0,0},{0,0,1,0},{0,0,0,1},{1,0,0,0}};
  const float rin[4]={0.25f,0.25f,0.25f,0.25f}; float rout[4]{};
  kg_pagerank_step4(adj, rin, rout, 0.85f);
  if (std::fabs(rout[0] - 0.25f) < 1e-4f && std::fabs(rout[2] - 0.25f) < 1e-4f) ++pass;

  KgTriple t1{1, 10, 100, 32767, 0}, t2{1, 10, 200, 32767, 0};
  if (kg_temporal_valid(500u, 100u, 1000u) && !kg_temporal_valid(1200u, 100u, 1000u) &&
      kg_functional_conflict(t1, t2, true) && !kg_functional_conflict(t1, t2, false)) ++pass;

  KgVaultHdr hdr; hdr.nodes=4u; hdr.edges=3u;
  if (std::fabs(kg_jaccard_mask32(0b1100u, 0b1010u) - (1.f/3.f)) < 1e-4f &&
      sizeof(KgVaultHdr) == 16u && hdr.valid()) ++pass;

  if (kg_a_self_check()) ++pass;

  std::printf("Phase 040 (D14-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
