#include <cstdio>
#include <cmath>
#include "domains/06_kv_cache/parts/d06_kv_b2.hpp"
using namespace tr::d06;

int main() {
  int pass = 0;
  float k[8]={.8f,-.4f,.2f,.6f,-.7f,.1f,.5f,-.3f}, v[8]={1.f,.5f,-.5f,.2f,.3f,-.8f,.4f,.1f};
  float ko[8]{}, vo[8]{};
  auto s8 = kv_pack_i8(k, v); kv_unpack_i8(s8, ko, vo);
  if (std::fabs(ko[0]-k[0]) < 0.02f && std::fabs(vo[5]-v[5]) < 0.02f) ++pass;

  auto s4 = kv_pack_i4(k, v); kv_unpack_i4(s4, ko, vo);
  if (std::fabs(ko[0]-k[0]) < 0.15f && std::fabs(vo[0]-v[0]) < 0.15f) ++pass;

  if (select_kv_tier(4u, 0.1f, 0.9f) == KvTier::L0_SRAM &&
      select_kv_tier(100u, 0.1f, 0.9f) == KvTier::L2_SD_COLD &&
      kv_cla_donor_layer(7u, 2u) == 6u) ++pass;

  const u8 buf[4] = {1, 2, 3, 4}; u16 crc = kv_crc16(buf, 4u);
  KvOffloadHeader hdr{}; hdr.crc16 = crc; hdr.tier = u8(KvTier::L2_SD_COLD);
  if (sizeof(KvOffloadHeader) == 20u && kv_validate_offload_hdr(hdr, crc) && !kv_validate_offload_hdr(hdr, crc^1u)) ++pass;

  float a[4]={1,0,0,0}, b[4]={1,0,0,0};
  if (std::fabs(kv_cosine_sim(a, b, 4u) - 1.f) < 1e-4f) ++pass;

  float m1[2]={2.f, 4.f}, m2[2]={6.f, 0.f};
  kv_merge_weighted(m1, m2, 2u, 1.f, 1.f);
  if (std::fabs(m1[0]-4.f) < 1e-4f && std::fabs(m1[1]-2.f) < 1e-4f) ++pass;

  float r0=1.f, r1=0.f; float th = kv_rope_shift_angle(2, 0, 8u);
  kv_apply_rope_shift2(r0, r1, th); kv_apply_rope_shift2(r0, r1, -th);
  if (std::fabs(r0-1.f) < 1e-5f && std::fabs(r1) < 1e-5f) ++pass;

  KvPrefetchQueue8 pq; KvPrefetchReq req{};
  pq.push(3u, 9u);
  if (pq.pop(req) && req.layer == 3u && req.blk == 9u && !pq.pop(req)) ++pass;

  const float aw[2] = {0.5f, 0.5f};
  KvHitStats hs; hs.record(true); hs.record(true); hs.record(false);
  KvDirtyMask32 dm; dm.mark(5u);
  if (kv_attn_entropy(aw, 2u) > 0.69f && kv_pyramid_budget(0u, 8u, 128u, 32u) == 128u &&
      kv_pyramid_budget(7u, 8u, 128u, 32u) == 32u && hs.hit_rate() > 0.66f &&
      kv_evict_needed(120u, 20u, 128u) == 12u && dm.dirty(5u) &&
      std::fabs(kv_ttft_saved_ms(100u, 1.5f) - 150.f) < 1e-4f) ++pass;

  if (kv_b_self_check()) ++pass;

  std::printf("Phase 017 (D06-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
