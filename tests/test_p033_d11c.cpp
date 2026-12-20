#include <cstdio>
#include <cmath>
#include "d11_rag_c2.hpp"
using namespace tr::d11;

int main() {
  int pass = 0;
  const GraphEdge E[3]={{1,2,0,100},{1,3,0,100},{2,4,0,100}}; u32 nb[4]{};
  if (graph_expand_1hop(E, 3u, 1u, nb, 4u) == 2u && nb[0] == 2u && nb[1] == 3u) ++pass;

  const u32 rk[5]={1,2,3,4,5}; u32 ord[5]{}; lost_in_middle_order(rk, 5u, ord);
  if (ord[0] == 1u && ord[1] == 3u && ord[2] == 5u && ord[3] == 4u && ord[4] == 2u) ++pass;

  float lut[4][16]{}; lut[0][1]=1.f; lut[1][2]=2.f; lut[2][3]=3.f; lut[3][4]=4.f;
  const u8 code[4]={1,2,3,4};
  if (std::fabs(pq_lut_dist_4(lut, code) - 10.f) < 1e-4f &&
      panini_anuvritti_carry(0b1100u, 0b0011u, 0b0100u) == 0b1011u) ++pass;

  SelfRagCritique ok{0.8f, 0.7f, 0.9f}, bad{0.8f, 0.3f, 0.9f};
  if (ok.accept() && !bad.accept() && prefer_cag_over_rag(4000u, 8192u) && !prefer_cag_over_rag(9000u, 8192u)) ++pass;

  const char* txt = "Hello world. Next line";
  MinHash4 m1, m2; m1.update(10u); m1.update(20u); m2.update(10u); m2.update(20u);
  RagHitTelemetry tel{100, 35, 10};
  if (find_sentence_break(txt, 22u, 16u) == 12u && m1.sim(m2) == 1.f &&
      tel.cache_hit_pm() == 350u && doc_authority_boost(1.f, 0u) > doc_authority_boost(1.f, 3u)) ++pass;

  if (passage_keep_ratio(100u, 120u) == 1.f && std::fabs(passage_keep_ratio(100u, 30u) - 0.45f) < 1e-4f) ++pass;

  const float Q[4]={1.f,0.f, 0.f,1.f}, D[4]={0.f,1.f, 1.f,0.f};
  if (std::fabs(colbert_maxsim(Q, 2u, D, 2u, 2u) - 2.f) < 1e-4f) ++pass;

  RagFilterPred fp{0b1010u, 2024u}; const u8 good[3]={'a','b','\n'}, evil[2]={'a', 0x01};
  if (fp.matches(1u, 2026u) && !fp.matches(0u, 2026u) && rag_needs_compaction(30u, 100u) &&
      chunk_safe_for_prompt(good, 3u) && !chunk_safe_for_prompt(evil, 2u)) ++pass;

  const u32 ret[3]={5, 9, 2}, gold[2]={9, 2};
  RagSnapshotHdr hdr; hdr.crc = rag_fnv_checksum(good, 3u);
  if (rag_recall_at_k(ret, 3u, gold, 2u) == 1.f && std::fabs(rag_mrr(ret, 3u, 9u) - 0.5f) < 1e-4f &&
      sizeof(RagSnapshotHdr) == 16u && hdr.valid() && hdr.crc != 0u) ++pass;

  if (domain11_full_lock()) ++pass;

  std::printf("Phase 033 (D11-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
