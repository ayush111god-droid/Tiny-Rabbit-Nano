#pragma once
#include <cstdint>
#include <cmath>
#include "d11_rag_a1.hpp"
namespace tr::d11 {
// D11P11-P13: RRF fusion, weighted hybrid score & MMR diversity score
inline float rrf_score(u32 rank_1based, float k=60.f) { return 1.f / (k + float(rank_1based)); }
inline float hybrid_fuse_score(float dense, float sparse, float alpha=0.6f) {
  float a = alpha < 0.f ? 0.f : (alpha > 1.f ? 1.f : alpha);
  return a * dense + (1.f - a) * sparse;
}
inline float mmr_score(float rel, float max_sim, float lambda=0.7f) {
  return lambda * rel - (1.f - lambda) * max_sim;
}
// D11P14-P15: 64-bit Bloom lexical pre-filter & 16-slot chunk deduplicator
struct BloomFilter64 {
  u64 bits=0;
  void add(u32 h) { bits |= (1ull<<(h&63u)) | (1ull<<((h>>6u)&63u)); }
  bool maybe_contains(u32 h) const {
    u64 m = (1ull<<(h&63u)) | (1ull<<((h>>6u)&63u));
    return (bits & m) == m;
  }
};
struct ChunkDedupSet16 {
  u32 hashes[16]{}; u8 cnt=0;
  bool insert_unique(u32 h) {
    for (u8 i=0;i<cnt;++i) if (hashes[i]==h) return false;
    if (cnt>=16u) return false;
    hashes[cnt++]=h; return true;
  }
};
// D11P16-P18: Context token budget packer, Pramana citation span & Jaccard mask
struct ContextBudgetPack {
  u32 cap_tok=1024, used_tok=0, chunks=0;
  bool try_add(u32 tok) {
    if (used_tok + tok > cap_tok) return false;
    used_tok += tok; ++chunks; return true;
  }
  u32 remaining() const { return cap_tok>=used_tok ? cap_tok-used_tok : 0u; }
};
struct CitationSpan { u32 doc_id=0; u16 chunk_idx=0, score_q15=0; };
inline float mask_jaccard_u32(u32 a, u32 b) {
  u32 u = a | b, inter = a & b;
  if (!u) return 0.f;
  u32 cu=0, ci=0;
  for (int i=0;i<32;++i) { if (u&(1u<<i)) ++cu; if (inter&(1u<<i)) ++ci; }
  return float(ci) / float(cu);
}
// D11P19-P20: "TRRG" 16B RAG index header & D11-A self-check
struct RagIndexHdr {
  u32 magic=0x47525254u; u16 ver=1, dim=64; u32 num_chunks=0, crc=0;
  bool valid() const { return magic==0x47525254u && ver>=1u && dim>0u; }
};
inline bool rag_a_self_check() {
  const float a[2]={1.f,0.f}, b[2]={1.f,0.f};
  BloomFilter64 bf; u32 h = fnv1a_token_hash("Panini", 6u); bf.add(h);
  RagIndexHdr hdr; hdr.num_chunks=10u;
  return std::fabs(cosine_sim_f32(a, b, 2u) - 1.f) < 1e-4f && bf.maybe_contains(h) &&
         hdr.valid() && plan_chunk_count(100, 40, 10) == 3u;
}
} // namespace tr::d11
