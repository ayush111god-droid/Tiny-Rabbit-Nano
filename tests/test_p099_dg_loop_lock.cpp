#include <cstdio>
#include "dg_live_loop_lock.hpp"
using namespace tr::evo;
int main() {
  int pass = 0;
  CoreSeal seal{0x10u, 0x20u, 0x30u, 0x40u}, bad{0x10u, 0x99u, 0x30u, 0x40u};
  DarwinGodelLoop loop; loop.init(seal);
  MutationProposal p{0u, 24u, 3u, 0u, 0x5555u, 16384u, 8192u};
  SandboxResult r{1u, 12u, 12u, 840u, 890u, 845u, 920u, 0x7777u, 0x7777u, 16384u};
  if (loop.step(p, r, seal, 20u, true, true) == LoopOutcome::HALTED_GPIO4) ++pass;
  if (loop.step(p, r, seal, 20u, false, false) == LoopOutcome::AWAITING_OWNER) ++pass;
  auto r_bad = r; r_bad.pramana_pm = 700u;
  if (loop.step(p, r_bad, seal, 20u, true, false) == LoopOutcome::REJECTED_SANDBOX) ++pass;
  if (loop.step(p, r, bad, 20u, true, false) == LoopOutcome::REJECTED_ARCHIVE) ++pass;
  u32 eid1 = 0u;
  if (loop.step(p, r, seal, 20u, true, false, &eid1) == LoopOutcome::PROMOTED && eid1 >= 1801u) ++pass;
  if (loop.promoted_count == 1u && loop.cycles == 5u) ++pass;
  MutationProposal p2{eid1, 20u, 4u, 0u, 0x6666u, 8192u, 4096u};
  SandboxResult r2{1u, 12u, 12u, 890u, 930u, 892u, 950u, 0x8888u, 0x8888u, 8192u};
  u32 eid2 = 0u;
  if (loop.step(p2, r2, seal, 20u, true, false, &eid2) == LoopOutcome::PROMOTED && eid2 == eid1 + 1u) ++pass;
  if (loop.archive.lineage_depth(eid2) == 2u) ++pass;
  auto cert = make_dg_lock_cert(loop);
  if (dg_lock_cert_valid(cert) && cert.promoted == 2u) ++pass;
  cert.promoted = 99u;
  if (!dg_lock_cert_valid(cert)) ++pass;
  if (dg_p099_self_check()) ++pass;
  if (dg_full_engine_lock()) ++pass;
  std::printf("Phase 099 (Darwin-Godel ENGINE LOCK) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
