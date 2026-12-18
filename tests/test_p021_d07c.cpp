#include <cstdio>
#include <cmath>
#include "d07_membw_c2.hpp"
using namespace tr::d07;

int main() {
  int pass = 0;
  ScratchWatermark sw{1024u, 0u, 0u};
  if (sw.alloc(600u) && !sw.alloc(500u) && sw.peak == 600u) { sw.reset(); if (sw.cur == 0u && sw.peak == 600u) ++pass; }

  if (is_cache_thrashing(65536u, 32768u, 0.4f) && !is_cache_thrashing(16384u, 32768u, 0.4f)) ++pass;

  BusFrameHeader fh{}; fh.len=256; fh.src=1; fh.dst=2;
  if (sizeof(BusFrameHeader) == 16u && validate_bus_frame(fh)) ++pass;

  if (std::fabs(bw_budget_ms_layer(10.f, 20u, 0.5f) - 2.5f) < 1e-4f &&
      std::fabs(stream_overlap_ratio(5.f, 5.f) - 0.5f) < 1e-4f) ++pass;

  const u8 in[4]={3,12,7,15}; u8 pk[2]{}, out[4]{};
  bitpack_u4(in, pk, 2u); bitunpack_u4(pk, out, 2u);
  if (out[0]==3 && out[1]==12 && out[2]==7 && out[3]==15) ++pass;

  if (thermal_burst_bytes(85.f)==1024u && thermal_burst_bytes(75.f)==2048u &&
      std::fabs(dram_row_hit_rate(80u, 20u) - 0.8f) < 1e-4f) ++pass;

  const u16 a[2]={10,20}, b[2]={30,40}; u16 m[4]{}, oa[2]{}, ob[2]{};
  interleave_u16(a, b, m, 2u); deinterleave_u16(m, oa, ob, 2u);
  if (m[0]==10 && m[1]==30 && oa[1]==20 && ob[1]==40) ++pass;

  const u8 zp[8]{}, nz[8]{0,0,1,0,0,0,0,0};
  if (is_zero_page(zp, 8u) && !is_zero_page(nz, 8u) && std::fabs(mem_stride_waste(4u, 16u) - 0.75f) < 1e-4f) ++pass;

  if (dma_ring_free(16u, 5u, 11u) == 10u && std::fabs(effective_read_mbps(50000u, 2.f) - 25.f) < 1e-4f &&
      sd_wear_bucket(7u, 3u, 8u) == 2u &&
      check_membw_health(true, true, false, 0.6f) == MemBwHealth::OK &&
      check_membw_health(true, true, true, 0.6f) == MemBwHealth::THRASHING) ++pass;

  if (domain07_full_lock() == 60u) ++pass;

  std::printf("Phase 021 (D07-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
