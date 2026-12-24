#include <cstdio>
#include "c10_kalachakra_mem.hpp"
using namespace tr::refinery;
int main() {
  int pass = 0;
  u16 buf[13]{}; ghanapatha_encode_3(11u, 22u, 33u, buf);
  if (buf[0]==11u && buf[6]==33u && buf[12]==33u) ++pass;
  u16 a=0, b=0, c=0; ghanapatha_recover_3(buf, a, b, c);
  if (a==11u && b==22u && c==33u) ++pass;
  buf[0]=0xFFFFu; buf[9]=0xEEEEu; // 2 corruptions in 'a' (5 copies -> 3 intact!)
  buf[1]=0xDDDDu; buf[8]=0xCCCCu; // 2 corruptions in 'b' (5 copies -> 3 intact!)
  buf[6]=0xBBBBu;                 // 1 corruption in 'c' (3 copies -> 2 intact!)
  ghanapatha_recover_3(buf, a, b, c);
  if (a==11u && b==22u && c==33u) ++pass;
  u16 s1[3]={1u,2u,3u}, s2[3]={3u,2u,1u};
  if (ghanapatha_bidir_hash(s1, 3u) != ghanapatha_bidir_hash(s2, 3u)) ++pass;
  if (kalachakra_retention(1.0f, 100u, 100u) > 0.49f && kalachakra_retention(1.0f, 100u, 100u) < 0.51f) ++pass;
  if (plane_route_action(MemPlane::AUDIT, 0.0f, 0u) == 3u) ++pass;
  if (plane_route_action(MemPlane::EPISODIC, 0.7f, 5u) == 1u) ++pass;
  if (plane_route_action(MemPlane::RAG, 0.1f, 0u) == 2u) ++pass;
  if (plane_route_action(MemPlane::COLD_ARCHIVE, 0.05f, 0u) == 0u) ++pass;
  MemFabric10 mf; mf.set_plane(MemPlane::SEMANTIC, 1000u); mf.set_plane(MemPlane::GRAPH, 2000u);
  if (mf.total_bytes() == 3000u && mf.within_budget(3000u) && !mf.within_budget(2999u)) ++pass;
  if (chamber09_self_check() && chamber10_self_check()) ++pass;
  if (refinery_p095_lock()) ++pass;
  std::printf("Phase 095 (Refinery C09-C10) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
