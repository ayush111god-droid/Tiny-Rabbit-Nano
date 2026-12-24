#include <cstdio>
#include "d30_gov_c2.hpp"
#include "c12_gluttony_lock.hpp"
#include "dg_live_loop_lock.hpp"
#include "g05_gluttony_campaign_lock.hpp"
#include "hw04_v31_final_release_lock.hpp"
int main() {
  int pass = 0;
  bool l1 = tr::d30::layer1_complete_lock();
  bool l2 = tr::refinery::refinery_all_12_chambers_lock();
  bool dg = tr::evo::dg_full_engine_lock();
  bool gl = tr::gluttony::gluttony_full_campaign_lock();
  bool hw = tr::hw::cluster_3board_all_locked();
  if (l1) ++pass;
  if (l2) ++pass;
  if (dg) ++pass;
  if (gl) ++pass;
  if (hw) ++pass;
  tr::hw::BoardAConfig ba{}; tr::hw::BoardBConfig bb{}; tr::hw::BoardCConfig bc{};
  auto cert = tr::hw::make_v31_release_cert(l1, l2, dg, gl, ba, bb, bc);
  if (tr::hw::v31_release_cert_valid(cert)) ++pass;
  if (cert.l1_parts == 1800u && cert.l2_parts == 1800u && cert.phases_locked == 108u) ++pass;
  auto bad_crc = cert; bad_crc.phases_locked = 107u;
  if (!tr::hw::v31_release_cert_valid(bad_crc)) ++pass;
  auto bad_spi = bc; bad_spi.spi_chip_wired = 1u;
  if (!tr::hw::v31_release_cert_valid(tr::hw::make_v31_release_cert(l1, l2, dg, gl, ba, bb, bad_spi))) ++pass;
  auto bad_rf = bb; bad_rf.wifi_off = 0u;
  if (!tr::hw::v31_release_cert_valid(tr::hw::make_v31_release_cert(l1, l2, dg, gl, ba, bad_rf, bc))) ++pass;
  if (!tr::hw::v31_release_cert_valid(tr::hw::make_v31_release_cert(false, l2, dg, gl, ba, bb, bc))) ++pass;
  if (l1 && l2 && dg && gl && hw && tr::hw::v31_release_cert_valid(cert)) ++pass;
  std::printf("Phase 108 (TINY RABBIT NANO v3.1 FINAL LOCK) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
