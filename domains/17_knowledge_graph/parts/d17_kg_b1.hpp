#pragma once
#include <cstdint>
#include <cmath>
namespace tr::d17 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D17P21-P23: Compact 8-node CSR graph & exact Dijkstra shortest path
struct CsrGraph8 {
  u8 n=0, m=0;
  u8 row_ptr[9]{}, col_idx[24]{};
  u16 weight[24]{};
};
inline u16 csr_edge_weight(const CsrGraph8& g, u8 u, u8 v) {
  if (u >= g.n || v >= g.n) return 0u;
  for (u8 e=g.row_ptr[u]; e<g.row_ptr[u+1u]; ++e) if (g.col_idx[e] == v) return g.weight[e];
  return 0u;
}
inline u16 csr_dijkstra_dist(const CsrGraph8& g, u8 src, u8 dst) {
  if (src >= g.n || dst >= g.n) return 0xFFFFu;
  u16 dist[8]; bool vis[8]{};
  for (u8 i=0; i<8u; ++i) dist[i] = 0xFFFFu;
  dist[src] = 0u;
  for (u8 it=0; it<g.n; ++it) {
    int u = -1; u16 best = 0xFFFFu;
    for (u8 i=0; i<g.n; ++i) if (!vis[i] && dist[i] < best) { best = dist[i]; u = int(i); }
    if (u < 0) break;
    vis[u] = true;
    for (u8 e=g.row_ptr[u]; e<g.row_ptr[u+1u]; ++e) {
      u8 v = g.col_idx[e]; u32 nd = u32(dist[u]) + u32(g.weight[e]);
      if (nd < dist[v]) dist[v] = u16(nd);
    }
  }
  return dist[dst];
}
// D17P24-P26: 4-node Personalized PageRank, k-hop mask & Adamic-Adar link score
inline void kg_personalized_pr4(const float adj[4][4], u8 seed, u8 iters, float out[4], float alpha=0.85f) {
  for (int i=0; i<4; ++i) out[i] = (i == int(seed)) ? 1.f : 0.f;
  for (u8 it=0; it<iters; ++it) {
    float nxt[4] = {0.f, 0.f, 0.f, 0.f};
    nxt[seed & 3u] += (1.f - alpha);
    for (int u=0; u<4; ++u) {
      float row_sum = 0.f; for (int v=0; v<4; ++v) row_sum += adj[u][v];
      if (row_sum > 1e-6f) {
        for (int v=0; v<4; ++v) if (adj[u][v] > 0.f) nxt[v] += alpha * out[u] * (adj[u][v] / row_sum);
      } else nxt[seed & 3u] += alpha * out[u];
    }
    for (int i=0; i<4; ++i) out[i] = nxt[i];
  }
}
inline u16 kg_subgraph_k_hop_mask(const u16 adj_mask[16], u8 seed, u8 k) {
  if (seed >= 16u) return 0u;
  u16 vis = u16(1u << seed), frontier = vis;
  for (u8 step=0; step<k; ++step) {
    u16 nxt = 0u;
    for (u8 u=0; u<16u; ++u) if (frontier & u16(1u << u)) nxt = u16(nxt | adj_mask[u]);
    frontier = u16(nxt & ~vis);
    vis = u16(vis | frontier);
  }
  return vis;
}
inline u8 kg_pop16(u16 x) { u8 c=0u; while (x) { x = u16(x & (x - 1u)); ++c; } return c; }
inline float kg_link_adamic_adar(const u16 adj_mask[16], u8 u, u8 v) {
  u16 shared = u16(adj_mask[u] & adj_mask[v]); float s = 0.f;
  for (u8 w=0; w<16u; ++w) if (shared & u16(1u << w)) {
    u8 d = kg_pop16(adj_mask[w]); s += 1.f / std::log(float(d < 2u ? 2u : d));
  }
  return s;
}
// D17P27-P30: Alias resolve, triple hash, 64-bit Bloom filter & Navya-Nyaya Vyapti
inline u32 kg_entity_alias_resolve(u32 ah, const u32* keys, const u32* ids, u8 n) {
  for (u8 i=0; i<n; ++i) if (keys[i] == ah) return ids[i];
  return 0u;
}
inline u32 kg_triple_hash(u32 s, u16 r, u32 o) {
  u32 h = 2166136261u ^ s; h *= 16777619u;
  h ^= u32(r); h *= 16777619u; h ^= o; return h * 16777619u;
}
inline void kg_bloom64_add(u64& bf, u32 th) {
  bf |= (1ull << (th & 63u)) | (1ull << ((th >> 11) & 63u));
}
inline bool kg_bloom64_might_have(u64 bf, u32 th) {
  u64 m = (1ull << (th & 63u)) | (1ull << ((th >> 11) & 63u));
  return (bf & m) == m;
}
inline float kg_vyapti_strength(u32 co_occur, u32 total_hetu, u32 counterexamples) {
  if (counterexamples > 0u || total_hetu == 0u) return 0.f;
  return float(co_occur) / float(total_hetu);
}
} // namespace tr::d17
