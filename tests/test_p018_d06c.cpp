#include <cstdio>
#include <cmath>
#include "domains/06_kv_cache/parts/d06_kv_c2.hpp"
using namespace tr::d06;

int main() {
  int pass = 0;
  KvSeqTable8 st; st.add(101u, 10u); st.add(102u, 2u); st.add(103u, 5u);
  if (st.select_preempt() == 1) ++pass;

  float frag = kv_fragmentation_ratio(40u, 4u, 16u);
  if (std::fabs(frag - 0.375f) < 1e-4f && kv_defrag_needed(frag, 2u, 32u)) ++pass;

  u32 idx[6]={10,11,12,13,14,15}; const u8 keep[6]={1,0,1,0,1,1};
  if (kv_compact_indices(idx, keep, 6u) == 4u && idx[1] == 12u && idx[3] == 15u) ++pass;

  KvPinMask32 pm; pm.pin(0u); pm.pin(1u);
  const u32 ts[4]={1u, 2u, 9u, 5u};
  if (kv_evict_lru_unpinned(ts, 4u, pm) == 3) ++pass;

  if (kv_sd_clusters_32k(65537u) == 3u && kv_thermal_ctx_cap(1024u, 85.f) == 256u &&
      kv_thermal_ctx_cap(1024u, 75.f) == 512u) ++pass;

  const u32 a[8]={1,2,3,4,5,6,7,8}, b[8]={1,2,3,4,5,9,7,8};
  if (kv_validate_bounds(30u, 2u, 16u, 32u) && !kv_validate_bounds(33u, 2u, 16u, 32u) &&
      kv_shared_prefix_blks(a, b, 8u, 2u) == 2u) ++pass;

  u8 secret[8]={1,2,3,4,5,6,7,8}; kv_secure_wipe(secret, 8u);
  u32 sum=0; for (int i=0;i<8;++i) sum+=secret[i];
  if (sum == 0u) ++pass;

  float imp[3]={1.0f, 2.0f, 4.0f}; kv_decay_importance(imp, 3u, 0.5f);
  if (std::fabs(kv_bw_gbps(1000u, 100u) - 10.f) < 1e-4f &&
      kv_adaptive_bits(4000u, 1000u) == 4u && kv_adaptive_bits(8000u, 1000u) == 2u &&
      std::fabs(imp[2] - 2.0f) < 1e-4f) ++pass;

  if (check_kv_health(true, 10u, false, 0.5f) == KvHealth::OK &&
      check_kv_health(true, 0u, false, 1.0f) == KvHealth::OOM_PREEMPT &&
      check_kv_health(false, 10u, false, 0.2f) == KvHealth::CORRUPT_BOUNDS) ++pass;

  if (domain06_full_lock() == 60u) ++pass;

  std::printf("Phase 018 (D06-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
