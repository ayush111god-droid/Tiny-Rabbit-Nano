#include <cstdio>
#include <cmath>
#include "d13_mag_c2.hpp"
using namespace tr::d13;

int main() {
  int pass = 0;
  if (catuskoti_merge(Catuskoti::TRUE, Catuskoti::FALSE) == Catuskoti::BOTH &&
      catuskoti_merge(Catuskoti::NEITHER, Catuskoti::TRUE) == Catuskoti::TRUE) ++pass;

  const float sp[4]={0.2f, 0.8f, 0.9f, 0.4f};
  MagSyncWatermark sw{10u, 12u, 10u}; bool ns = sw.needs_sync(); sw.align_all(12u);
  if (dream_promote_count(sp, 4u, 0.7f) == 2u && ns && !sw.needs_sync() &&
      mag_allow_device_sync(1u) && !mag_allow_device_sync(2u)) ++pass;

  MagAnchorPin8 ap; ap.pin(101u); ap.pin(202u);
  u16 st[3]={1000, 1000, 1000}; mag_decay_sweep(st, 3u, 0b001u, 800u);
  if (ap.is_pinned(101u) && !ap.is_pinned(303u) && st[0] == 1000u && st[1] == 800u) ++pass;

  if (std::fabs(mag_diversity_penalty(1.f, 0u) - 1.f) < 1e-4f &&
      mag_diversity_penalty(1.f, 2u) < 0.7f &&
      mag_cooldown_ok(10u, 7u, 3u) && !mag_cooldown_ok(9u, 7u, 3u) &&
      mag_plane_cap_ok(59u, 60u)) ++pass;

  MagVaultNonce vn{2u, 0u}; u64 n1 = vn.next(), n2 = vn.next();
  const u8 buf[4]={'M','A','G','!'};
  if (n2 == n1 + 1ull && mag_keyed_tag(buf, 4u, 0x1111u) != mag_keyed_tag(buf, 4u, 0x2222u)) ++pass;

  MagAuditRing8 ar; ar.log(1u, 55u); ar.log(2u, 55u);
  if (ar.cnt == 2u && ar.last_op() == 2u) ++pass;

  u32 ks[4]={10u, 20u, 10u, 30u};
  if (mag_forget_sweep(ks, 4u, 10u) == 2u && ks[0] == 0u && ks[2] == 0u && ks[1] == 20u) ++pass;

  if (std::fabs(mag_context_fit(1.f, 1.f, 1.f) - 1.f) < 1e-4f &&
      mag_cold_restore_fits(100u, 64u, 8192u) &&
      mag_darwin_promote_ready(15u, 900u) && !mag_darwin_promote_ready(5u, 950u)) ++pass;

  MagLockHdr hdr; hdr.atoms=60u; hdr.crc=mag_crc32(buf, 4u);
  if (sizeof(MagLockHdr) == 16u && hdr.valid() && hdr.crc != 0u) ++pass;

  if (domain13_full_lock()) ++pass;

  std::printf("Phase 039 (D13-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
