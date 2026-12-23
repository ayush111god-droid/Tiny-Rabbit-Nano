#include <cstdio>
#include <cmath>
#include "d14_kg_c2.hpp"
using namespace tr::d14;

int main() {
  int pass = 0;
  NyayaPanchavayava ok{true,true,true,true,true}, inc{true,true,false,true,true};
  if (ok.valid_proof() && !inc.valid_proof() && syadvada_nonempty(SYAD_ASTI | SYAD_AVAKTAVYA)) ++pass;

  const u8 lbl[16]={1,2,2,2,0,0,0,0,0,0,0,0,0,0,0,0};
  if (kg_label_prop_node(0b00001110u, lbl, 1u) == 2u) ++pass;

  u16 tri[16]{};
  tri[0]=u16((1u<<1)|(1u<<2)); tri[1]=u16((1u<<0)|(1u<<2)); tri[2]=u16((1u<<0)|(1u<<1));
  if (kg_triangle_count16(tri, 4u) == 1u && kg_subgraph_edges16(tri, 0b0111u) == 6u) ++pass;

  const u32 rp[4]={0, 2, 5, 6};
  KgOntologyRule rule{0b0001u, 0b0010u};
  if (kg_csr_deg(rp, 1u) == 3u && kg_path_rank_score(0.9f, 1u) > kg_path_rank_score(0.9f, 3u) &&
      rule.check(0u, 1u) && !rule.check(1u, 0u)) ++pass;

  if (kg_edge_key32(10u, 20u) == 0x000A0014u && kg_is_hub(4u, 3u, 6u) && !kg_is_hub(1u, 2u, 6u)) ++pass;

  u8 uf[16]; for (u8 i=0;i<16;++i) uf[i]=i;
  kg_uf_union16(uf, 1u, 3u); kg_uf_union16(uf, 3u, 7u);
  if (kg_uf_find16(uf, 7u) == kg_uf_find16(uf, 1u) && kg_uf_find16(uf, 2u) != kg_uf_find16(uf, 1u)) ++pass;

  KgWarmCache8 wc; wc.put(10u, 20u, 30u); u32 out=0;
  if (sizeof(KgNegatedFact) == 16u && kg_explain_tokens(5u, 12u) == 60u &&
      wc.get(10u, 20u, out) && out == 30u) ++pass;

  u16 adj[16]{}; adj[0]=u16(1u<<1);
  if (std::fabs(kg_noisy_or_conf(0.6f, 0.5f) - 0.8f) < 1e-4f && kg_orphan_count16(adj, 4u) == 2u) ++pass;

  const u8 b[4]={'T','R','K','L'};
  KgLockHdr hdr; hdr.nodes=8u; hdr.edges=12u; hdr.crc=kg_crc32(b, 4u);
  if (sizeof(KgLockHdr) == 16u && hdr.valid() && hdr.crc != 0u) ++pass;

  if (domain14_full_lock()) ++pass;

  std::printf("Phase 042 (D14-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
