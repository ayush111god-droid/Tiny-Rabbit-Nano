#pragma once
#include <cstdint>
#include <cmath>
#include "d14_kg_c1.hpp"
namespace tr::d14 {
// D14P51-P52: Union-Find entity canonicalization & cluster merge (16 nodes)
inline u8 kg_uf_find16(u8 par[16], u8 x) {
  x &= 15u;
  while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; }
  return x;
}
inline void kg_uf_union16(u8 par[16], u8 a, u8 b) {
  u8 ra = kg_uf_find16(par, a), rb = kg_uf_find16(par, b);
  if (ra != rb) par[rb] = ra;
}
// D14P53-P55: Explicit negative fact, explanation tokens & 8-slot KG hot cache
struct KgNegatedFact { u32 subj=0, pred=0, obj=0; u8 negated=1, pad[3]{}; };
inline u32 kg_explain_tokens(u32 n_triples, u32 toks_per_triple=12u) { return n_triples * toks_per_triple; }
struct KgWarmCache8 {
  u32 s[8]{}, p[8]{}, o[8]{}; u8 ok[8]{}, nxt=0;
  void put(u32 subj, u32 pred, u32 obj) { u8 i=nxt++&7u; s[i]=subj; p[i]=pred; o[i]=obj; ok[i]=1u; }
  bool get(u32 subj, u32 pred, u32& out) const {
    for (int i=0;i<8;++i) if (ok[i] && s[i]==subj && p[i]==pred) { out=o[i]; return true; }
    return false;
  }
};
// D14P56-P57: Noisy-OR evidence fusion & isolated orphan node counter
inline float kg_noisy_or_conf(float c1, float c2) {
  float a = c1<0.f?0.f:(c1>1.f?1.f:c1), b = c2<0.f?0.f:(c2>1.f?1.f:c2);
  return 1.f - (1.f - a) * (1.f - b);
}
inline u8 kg_orphan_count16(const u16 adj[16], u8 n) {
  u16 has_in=0;
  for (u8 u=0; u<n && u<16u; ++u) has_in |= adj[u];
  u8 orph=0;
  for (u8 u=0; u<n && u<16u; ++u) if (adj[u]==0u && !(has_in & (1u<<u))) ++orph;
  return orph;
}
// D14P58-P59: "TRKL" 16B KG lock header & IEEE CRC-32
struct KgLockHdr {
  u32 magic=0x4C4B5254u; u16 ver=1, nodes=0; u32 edges=0, crc=0;
  bool valid() const { return magic==0x4C4B5254u && ver>=1u; }
};
inline u32 kg_crc32(const u8* d, u32 n) {
  u32 c=0xFFFFFFFFu;
  for (u32 i=0;i<n;++i) {
    c^=d[i];
    for (int b=0;b<8;++b) c=(c&1u)?((c>>1u)^0xEDB88320u):(c>>1u);
  }
  return ~c;
}
// D14P60: Domain 14 full lock self-test
inline bool domain14_full_lock() {
  NyayaPanchavayava pf{true, true, true, true, true};
  u8 uf[16]; for (u8 i=0;i<16;++i) uf[i]=i; kg_uf_union16(uf, 2u, 5u);
  const u8 tag[4]={'T','R','K','L'};
  KgLockHdr hdr; hdr.nodes=16u; hdr.edges=20u; hdr.crc=kg_crc32(tag, 4u);
  return pf.valid_proof() && kg_uf_find16(uf, 5u)==kg_uf_find16(uf, 2u) &&
         std::fabs(kg_noisy_or_conf(0.5f, 0.5f) - 0.75f) < 1e-4f && hdr.valid() && hdr.crc!=0u;
}
} // namespace tr::d14
