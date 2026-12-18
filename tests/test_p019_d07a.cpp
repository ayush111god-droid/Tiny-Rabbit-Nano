#include <cstdio>
#include <cmath>
#include "d07_membw_a2.hpp"
using namespace tr::d07;

int main() {
  int pass = 0;
  alignas(32) u32 aligned_buf[4]{1,2,3,4};
  if (align_up_pow2(33u, 32u) == 64u && is_aligned_ptr(aligned_buf, 32u)) ++pass;

  float ai = roofline_ai(256.f, 128.f);
  auto t = compute_l1_tile(32768u, 4u);
  if (std::fabs(ai - 2.f) < 1e-4f && is_memory_bound(ai, 100.f, 10.f) && t.tm >= 32u) ++pass;

  DoubleBufState db; db.start_dma(); db.swap();
  if (db.front == 1u && db.back == 0u && !db.dma_busy) ++pass;

  float src[6]={1,9,2,9,3,9}, g[3]{}, dst[6]{};
  strided_gather_f32(g, src, 3u, 2u); strided_scatter_f32(dst, g, 3u, 2u);
  if (g[0]==1.f && g[2]==3.f && dst[4]==3.f) ++pass;

  float m[16]; for (int i=0;i<16;++i) m[i]=float(i);
  transpose_4x4(m);
  bool tr_ok = (m[1]==4.f && m[4]==1.f);
  transpose_4x4(m);
  if (tr_ok && m[1]==1.f && std::fabs(mem_bw_util(8.f, 10.f) - 0.8f) < 1e-4f &&
      prefetch_lines_hint(80.f, 10.f, 64u) >= 13u) ++pass;

  u8 vb[5]{}; u32 dec=0, sz=varint_encode_u32(300u, vb);
  if (sz == 2u && varint_decode_u32(vb, dec) == 2u && dec == 300u && zigzag_dec(zigzag_enc(-99)) == -99) ++pass;

  const i32 seq[4]={10, 13, 18, 20}; i32 enc[4]{}, out[4]{};
  delta_encode_i32(seq, enc, 4u); delta_decode_i32(enc, out, 4u);
  if (enc[1]==3 && out[3]==20) ++pass;

  const i8 sp[8]={1,0,0,0,0,-1,0,0}; u8 pk[16]{}; i8 up[8]{};
  u32 plen = rle_zero_pack_i8(sp, 8u, pk, 16u);
  u32 ulen = rle_zero_unpack_i8(pk, plen, up, 8u);
  if (plen == 6u && ulen == 8u && up[0]==1 && up[5]==-1 && bw_saved_ratio(8u, plen) == 0.25f) ++pass;

  u8 p12[3]{}; u16 a=0, b=0; pack_u12_pair(3001u, 4095u, p12); unpack_u12_pair(p12, a, b);
  PratyaharaRange pr{10u, 20u}; u32 cpy[4]{}; copy_u32_words(cpy, aligned_buf, 4u);
  if (a==3001u && b==4095u && pr.contains(15u) && !pr.contains(21u) && cpy[3]==4u &&
      sd_read_ms(10000u, 10.f, 1.f) == 2.f) ++pass;

  if (membw_a_self_check()) ++pass;

  std::printf("Phase 019 (D07-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
