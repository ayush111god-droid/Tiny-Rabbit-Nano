#include <cstdio>
#include <cstring>
#include "d30_gov_c2.hpp"
#include "c12_gluttony_lock.hpp"
#include "dg_live_loop_lock.hpp"
#include "g05_gluttony_campaign_lock.hpp"
#include "hw04_v31_final_release_lock.hpp"

int main(int argc, char** argv) {
  bool l1 = tr::d30::layer1_complete_lock();
  bool l2 = tr::refinery::refinery_all_12_chambers_lock();
  bool dg = tr::evo::dg_full_engine_lock();
  bool gl = tr::gluttony::gluttony_full_campaign_lock();
  bool hw = tr::hw::cluster_3board_all_locked();
  tr::hw::BoardAConfig ba{}; tr::hw::BoardBConfig bb{}; tr::hw::BoardCConfig bc{};
  auto cert = tr::hw::make_v31_release_cert(l1, l2, dg, gl, ba, bb, bc);
  std::printf("Tiny Rabbit : Nano v3.1.0 Live CLI\n");
  std::printf("  Layer-1 (1800): %s | Layer-2 (1800): %s | Darwin-Godel: %s\n",
              l1?"OK":"FAIL", l2?"OK":"FAIL", dg?"OK":"FAIL");
  std::printf("  GLUTTONY (5x):  %s | 3-Board ESP32:  %s | TR31 Cert:    %s\n",
              gl?"OK":"FAIL", hw?"OK":"FAIL", tr::hw::v31_release_cert_valid(cert)?"VALID":"INVALID");
  if (argc > 1 && std::strcmp(argv[1], "--evolve-demo") == 0) {
    tr::evo::CoreSeal seal{0x11u, 0x22u, 0x33u, 0x44u};
    tr::evo::DarwinGodelLoop loop; loop.init(seal);
    tr::evo::MutationProposal p{0u, 20u, 1u, 0u, 0xE1801u, 16384u, 8192u};
    tr::evo::SandboxResult r{1u, 50u, 50u, 840u, 910u, 845u, 920u, 0xCAFEu, 0xCAFEu, 16384u};
    tr::evo::u32 eid = 0u;
    auto out = loop.step(p, r, seal, 20u, true, false, &eid);
    std::printf("  [DARWIN-GODEL] Cycle 1 -> outcome=%u | allocated part=E%u | audit_tip=0x%08X\n",
                unsigned(out), unsigned(eid), unsigned(loop.audit_tip));
  }
  return tr::hw::v31_release_cert_valid(cert) ? 0 : 1;
}
