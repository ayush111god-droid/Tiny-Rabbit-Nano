#include <cstdio>
#include <cmath>
#include "d12_cag_c2.hpp"
using namespace tr::d12;

int main() {
  int pass = 0;
  TemplateSlotMap tm{800u, 200u};
  if (tm.cacheable_pm() == 800u) ++pass;

  u32 a[4]={40, 10, 30, 20}, b[4]={20, 40, 10, 30};
  bool diff_order = multi_doc_order_hash(a, 4u) != multi_doc_order_hash(b, 4u);
  bool same_set = cag_set_sig(a, 4u) == cag_set_sig(b, 4u);
  cag_canonical_sort4(a); cag_canonical_sort4(b);
  if (diff_order && same_set && multi_doc_order_hash(a, 4u) == multi_doc_order_hash(b, 4u)) ++pass;

  KvBlockCoWRef cow; cow.clone(); bool sh = cow.is_shared(); cow.release();
  if (sh && !cow.is_shared() && cag_prefill_skip_ms(500u, 100u) == 5000u &&
      select_warm_tier(true, 0u) == WarmTier::BOOT_PIN) ++pass;

  const u8 p1[4]={1,2,3,4}, p2[4]={4,3,2,1};
  if (cag_ghanapatha_hash(p1, 4u) != cag_ghanapatha_hash(p2, 4u)) ++pass;

  CagSessionFork sf{10u, 1u}; sf.fork();
  if (sf.branches == 2u && cag_pressure_evict_count(92u, 8u) == 4u &&
      cag_pressure_evict_count(60u, 8u) == 0u) ++pass;

  CagLayerSkipMask lm; lm.set_shared(3u);
  const float lv[2]={1.f, 2.f}, cv[2]={1.1f, 1.9f};
  CagEpochBus eb; u32 e1 = eb.cur_epoch; eb.bump();
  if (lm.is_shared(3u) && !lm.is_shared(2u) && std::fabs(cag_kv_drift_l1(lv, cv, 2u) - 0.1f) < 1e-4f &&
      !eb.is_valid(e1) && eb.is_valid(eb.cur_epoch)) ++pass;

  if (cag_sd_load_faster(500u, 20000u, 1000u, 100u) &&
      !cag_sd_load_faster(50000u, 1000u, 100u, 500u)) ++pass;

  if (sizeof(CagManifestEntry) == 16u && cag_hit_sla_ok(60u, 100u, 500u) &&
      resolve_cag_source(true, true, false) == CagSource::RAM_CAG &&
      resolve_cag_source(false, true, false) == CagSource::LIVE_PREFILL) ++pass;

  CagLockHdr hdr; hdr.entries=8u; hdr.crc=cag_crc32(p1, 4u);
  if (sizeof(CagLockHdr) == 16u && hdr.valid() && hdr.crc != 0u) ++pass;

  if (domain12_full_lock()) ++pass;

  std::printf("Phase 036 (D12-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
