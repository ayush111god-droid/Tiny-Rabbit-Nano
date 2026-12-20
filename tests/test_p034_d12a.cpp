#include <cstdio>
#include <cmath>
#include "d12_cag_a2.hpp"
using namespace tr::d12;

int main() {
  int pass = 0;
  const u32 t1[4]={10,20,30,40}, t2[4]={10,20,30,99};
  if (sizeof(CagSlotMeta) == 16u && prefix_hash_tokens(t1, 3u) == prefix_hash_tokens(t2, 3u) &&
      longest_common_prefix(t1, 4u, t2, 4u) == 3u) ++pass;

  CagPrefixTable8 tb;
  tb.put(100ull, true);
  for (u64 k=1; k<=8; ++k) tb.put(k, false);
  if (tb.find_hit(100ull) == 0 && tb.hits == 1u) ++pass;

  u64 kvb = cag_kv_bytes(8u, 4u, 64u, 512u, 2u);
  if (kvb == 4194304ull && cag_fits_ram(kvb, 8000000ull) && !cag_fits_ram(kvb, 4000000ull)) ++pass;

  auto wp = plan_cag_warmup(1000u, 256u, 5u);
  if (wp.chunks == 4u && wp.est_ms == 20u && std::fabs(cag_ttft_speedup(900u, 100u) - 10.f) < 1e-4f &&
      cag_ttl_fresh(1000ull, 900ull, 200ull) && !cag_ttl_fresh(1200ull, 900ull, 200ull)) ++pass;

  if (select_cag_tier(5u, 1024ull, 1000000ull) == CagTier::HOT_RAM &&
      select_cag_tier(0u, 1024ull, 1000000ull) == CagTier::COLD_SD &&
      cag_delta_recompute_toks(500u, 420u) == 80u) ++pass;

  const u8 buf[4]={'T','R','C','G'};
  if (kv_prefix_checksum(buf, 4u) != 0u && cag_reuse_pm(750u, 1000u) == 750u &&
      cag_evict_priority(10u, 1u, 10u) > cag_evict_priority(1u, 50u, 100u)) ++pass;

  CagSlotLock lk; lk.acquire(); bool locked = !lk.can_evict(); lk.release();
  if (locked && lk.can_evict() && cag_align_page_down(53u, 16u) == 48u) ++pass;

  CagMetrics cm; cm.record(true, 512u); cm.record(false, 0u);
  if (cm.hit_pm() == 500u && cm.saved_toks == 512ull) ++pass;

  CagDiskHdr hdr; hdr.layers=16u; hdr.toks=1024u; hdr.crc=kv_prefix_checksum(buf, 4u);
  if (sizeof(CagDiskHdr) == 16u && hdr.valid()) ++pass;

  if (cag_a_self_check()) ++pass;

  std::printf("Phase 034 (D12-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
