#pragma once
#include <cstdint>
#include <cmath>
#include "d12_cag_c1.hpp"
namespace tr::d12 {
// D12P51-P53: CLA layer skip mask, KV drift L1 norm & O(1) epoch invalidation
struct CagLayerSkipMask {
  u32 mask=0;
  void set_shared(u8 l) { if (l<32u) mask |= (1u<<l); }
  bool is_shared(u8 l) const { return l<32u && ((mask & (1u<<l)) != 0u); }
};
inline float cag_kv_drift_l1(const float* live, const float* cached, u32 n) {
  if (!n) return 0.f;
  float s=0.f; for (u32 i=0;i<n;++i) s += std::fabs(live[i] - cached[i]);
  return s / float(n);
}
struct CagEpochBus {
  u32 cur_epoch=1;
  void bump() { ++cur_epoch; }
  bool is_valid(u32 entry_epoch) const { return entry_epoch == cur_epoch; }
};
// D12P54-P57: SD-load vs live-prefill check, 16B manifest entry, SLA & fallback
inline bool cag_sd_load_faster(u32 kv_kb, u32 sd_kbps, u32 toks, u32 prefill_tps) {
  if (!sd_kbps || !prefill_tps) return false;
  u32 sd_ms = (kv_kb * 1000u) / sd_kbps;
  u32 pf_ms = (toks * 1000u) / prefill_tps;
  return sd_ms < pf_ms;
}
struct CagManifestEntry { u32 corpus_id=0, off_kb=0; u16 len_kb=0, toks=0; u32 epoch=0; };
inline bool cag_hit_sla_ok(u32 hits, u32 total, u32 min_pm=500u) {
  return total == 0u || (hits * 1000u) / total >= min_pm;
}
enum class CagSource : u8 { RAM_CAG=0, SD_CAG=1, LIVE_PREFILL=2 };
inline CagSource resolve_cag_source(bool in_ram, bool on_sd, bool sd_faster) {
  if (in_ram) return CagSource::RAM_CAG;
  return (on_sd && sd_faster) ? CagSource::SD_CAG : CagSource::LIVE_PREFILL;
}
// D12P58-P59: "TRCL" 16B CAG vault lock header & IEEE CRC-32
struct CagLockHdr {
  u32 magic=0x4C435254u; u16 ver=1, entries=0; u32 epoch=1, crc=0;
  bool valid() const { return magic==0x4C435254u && ver>=1u && epoch>=1u; }
};
inline u32 cag_crc32(const u8* d, u32 n) {
  u32 c=0xFFFFFFFFu;
  for (u32 i=0;i<n;++i) {
    c^=d[i];
    for (int b=0;b<8;++b) c=(c&1u)?((c>>1u)^0xEDB88320u):(c>>1u);
  }
  return ~c;
}
// D12P60: Domain 12 full lock self-test
inline bool domain12_full_lock() {
  u32 d[4]={9,2,7,1}; cag_canonical_sort4(d);
  const u8 msg[4]={'T','R','C','L'};
  CagLockHdr hdr; hdr.entries=4u; hdr.crc=cag_crc32(msg, 4u);
  return d[0]==1u && d[3]==9u && cag_ghanapatha_hash(msg, 4u)!=0ull &&
         hdr.valid() && hdr.crc!=0u && resolve_cag_source(false, true, true)==CagSource::SD_CAG;
}
} // namespace tr::d12
