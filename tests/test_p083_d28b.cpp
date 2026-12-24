#include <cstdio>
#include <cmath>
#include "d28_safe_b2.hpp"
using namespace tr::d28;

int main() {
  int pass = 0;
  u32 v = 0u;
  if (tmr_vote_u32(7u, 9u, 7u, v) && v == 7u && !tmr_vote_u32(1u, 2u, 3u, v)) ++pass;

  if (std::fabs(availability_ratio(999.f, 1.f) - 0.999f) < 1e-4f &&
      sla_nines_ok(0.999f, 0.995f)) ++pass;

  if (cluster_quorum_alive(2u, 3u) && !cluster_quorum_alive(1u, 3u)) ++pass;

  if (board_b_radio_isolated(false, false) && !board_b_radio_isolated(true, false)) ++pass;

  if (chaos_fault_allowed(false, true, 1u) && !chaos_fault_allowed(true, true, 1u) &&
      !chaos_fault_allowed(false, true, 2u)) ++pass;

  if (error_budget_rem_pm(50u, 15u) == 35u && error_budget_rem_pm(50u, 60u) == 0u) ++pass;

  SafeWalRing8 wal;
  wal.append({1u, 0xAAu, 1u}); wal.append({2u, 0xBBu, 0u});
  if (wal.latest_committed_hash() == 0xAAu) ++pass;

  if (atomic_checkpoint_swap_ok(0x1234u, 0x1234u, true) &&
      !atomic_checkpoint_swap_ok(0x1234u, 0x1234u, false)) ++pass;

  if (degraded_mode_safe(true, true, false) && !degraded_mode_safe(false, true, true) &&
      graceful_shutdown_ok(true, true) && !graceful_shutdown_ok(true, false)) ++pass;

  if (safe_b_self_check()) ++pass;

  std::printf("Phase 083 (D28-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
