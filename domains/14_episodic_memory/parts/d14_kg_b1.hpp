#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d14 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D14P21-P22: TransE L1 & DistMult KG embedding link-prediction scores
inline float transe_score_l1(const float* h, const float* r, const float* t, u32 d) {
  float s=0.f; for (u32 i=0;i<d;++i) s += std::fabs(h[i] + r[i] - t[i]); return -s;
}
inline float distmult_score(const float* h, const float* r, const float* t, u32 d) {
  float s=0.f; for (u32 i=0;i<d;++i) s += h[i] * r[i] * t[i]; return s;
}
// D14P23: Zero-heap 16-node BFS shortest path length (-1 if unreachable)
inline int kg_shortest_path_len16(const u16 adj[16], u8 src, u8 dst) {
  if (src>=16u || dst>=16u) return -1;
  if (src == dst) return 0;
  u16 vis = u16(1u << src), front = vis;
  for (int dist=1; dist<16 && front; ++dist) {
    u16 nxt = 0;
    for (u8 u=0;u<16;++u) if (front & (1u<<u)) nxt |= adj[u];
    nxt = u16(nxt & ~vis);
    if (nxt & (1u<<dst)) return dist;
    vis |= nxt; front = nxt;
  }
  return -1;
}
// D14P24-P25: Ontology is_a subsumption & Lowest Common Ancestor (LCA)
inline bool kg_is_ancestor(const int8_t par[16], u8 child, u8 anc) {
  int cur = child;
  for (int step=0; step<16 && cur>=0 && cur<16; ++step) {
    if (cur == int(anc)) return true;
    cur = par[cur];
  }
  return false;
}
inline int kg_lca_node(const int8_t par[16], u8 a, u8 b) {
  u16 anc_a = 0; int cur = a;
  for (int s=0; s<16 && cur>=0 && cur<16; ++s) { anc_a |= u16(1u<<cur); cur = par[cur]; }
  cur = b;
  for (int s=0; s<16 && cur>=0 && cur<16; ++s) { if (anc_a & (1u<<cur)) return cur; cur = par[cur]; }
  return -1;
}
// D14P26: Navya-Nyaya Hetvabhasa (inference fallacy) detector
enum class NyayaFallacy : u8 { NONE=0, ASIDDHA=1, VIRUDDHA=2, ANAIKANTIKA=3, BADHITA=4 };
inline NyayaFallacy detect_hetvabhasa(bool hetu_proven, bool contradicts_sadhya, bool has_counterex, bool defeated_by_pratyaksha) {
  if (defeated_by_pratyaksha) return NyayaFallacy::BADHITA;
  if (!hetu_proven) return NyayaFallacy::ASIDDHA;
  if (contradicts_sadhya) return NyayaFallacy::VIRUDDHA;
  return has_counterex ? NyayaFallacy::ANAIKANTIKA : NyayaFallacy::NONE;
}
// D14P27-P30: Pearl do(X) cut, Adamic-Adar, 4-ary hyperedge & symmetry check
inline void kg_causal_do_cut(u16 adj[16], u8 intervened_x) {
  if (intervened_x>=16u) return;
  u16 clr = u16(~(1u << intervened_x));
  for (int i=0;i<16;++i) adj[i] &= clr;
}
inline float kg_adamic_adar16(const u16 adj[16], u8 a, u8 b) {
  if (a>=16u || b>=16u) return 0.f;
  u16 common = u16(adj[a] & adj[b]); float s=0.f;
  for (u8 w=0;w<16;++w) if (common & (1u<<w)) {
    u32 deg=0; for (u8 k=0;k<16;++k) if (adj[w]&(1u<<k)) ++deg;
    s += 1.f / std::log(2.f + float(deg));
  }
  return s;
}
struct KgHyperedge4 { u32 rel=0; u32 nodes[4]{}; u8 arity=0, pad[3]{}; };
inline bool kg_edge_symmetric(const u16 adj[16], u8 a, u8 b) {
  return a<16u && b<16u && (bool(adj[a]&(1u<<b)) == bool(adj[b]&(1u<<a)));
}
} // namespace tr::d14
