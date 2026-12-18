#include <cstdio>
#include <cmath>
#include "d07_membw_b2.hpp"
using namespace tr::d07;

int main() {
  int pass = 0;
  StreamWindow sw{0, 4096, 65536}; sw.slide_to(5000, 4096);
  if (sw.off == 4096u && sw.contains(5000u, 100u) && !sw.contains(9000u, 100u)) ++pass;

  SlabRing8 sr; SlabDesc d{}; sr.push(7u, 1024u, 512u);
  if (sr.pop(d) && d.id == 7u && d.off == 1024u && !sr.pop(d)) ++pass;

  float mat[32]{}, tile[16]{}, back[32]{};
  for (int i=0;i<32;++i) mat[i]=float(i);
  pack_blocked_4x4(mat, 8u, tile); unpack_blocked_4x4(tile, back, 8u);
  if (tile[4] == 8.f && back[8] == 8.f && back[27] == 27.f) ++pass;

  const float A[10]={1,2, 3,4, 5,6, 7,8, 9,10}, x[2]={1,1}; float y[5]{};
  gemv_tiled_f32(A, x, y, 5u, 2u);
  if (y[0]==3.f && y[3]==15.f && y[4]==19.f) ++pass;

  ReadSpan m{};
  if (coalesce_reads({100, 50}, {160, 40}, 16u, m) && m.off == 100u && m.len == 100u &&
      !coalesce_reads({100, 50}, {300, 40}, 16u, m)) ++pass;

  const u8 p[4]={0xAA,0x55,0x00,0x00}, c[4]={0xFF,0x55,0x00,0x00}; u8 x1[4]{}, x2[4]{};
  xor_delta_u8(p, c, x1, 4u); xor_delta_u8(p, x1, x2, 4u);
  if (byte_swap_u32(0x12345678u)==0x78563412u && x2[0]==0xFFu && count_zero_bytes(c,4u)==2u &&
      choose_xfer_codec(0.5f, false)==XferCodec::RLE_ZERO && choose_xfer_codec(0.1f, true)==XferCodec::VARINT_DELTA) ++pass;

  auto bp = plan_dma_bursts(10000u, 4096u);
  BwEwmaMeter bw; bw.record(20000u, 2.f);
  if (bp.chunks == 3u && bp.last_bytes == 1808u && std::fabs(bw.mbps - 10.f) < 1e-4f) ++pass;

  if (cache_line_span(60u, 8u, 64u) == 2u && cache_line_span(64u, 8u, 64u) == 1u &&
      false_sharing_safe(64u, 128u, 64u) && !false_sharing_safe(64u, 96u, 64u)) ++pass;

  const u8 fdata[4]={1,2,3,4};
  if (std::fabs(spi_psram_mbps(80.f, 4u, 0.75f) - 30.f) < 1e-4f &&
      prefetch_queue_depth(5.f, 2.f) == 3u && fletcher16(fdata, 4u) == 0x140Au) ++pass;

  if (membw_b_self_check()) ++pass;

  std::printf("Phase 020 (D07-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
