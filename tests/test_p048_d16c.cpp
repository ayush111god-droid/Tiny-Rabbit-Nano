#include <cstdio>
#include "d16_proc_c2.hpp"
using namespace tr::d16;

int main() {
  int pass = 0;
  ProcSkill s{1u, 0x10u, 5u, 4u, 3u, 1u, 1u, 0u};
  apply_skill_delta(s, {5u, 2u, 1u});
  if (s.step_count == 5u && s.version == 2u && s.pinned == 1u) ++pass;

  u32 fp1 = proc_skill_fingerprint(0x10u, 5u, 2u, 0b11u);
  u32 fp2 = proc_skill_fingerprint(0x10u, 5u, 3u, 0b11u);
  if (fp1 != fp2 && proc_shadow_ab_winner(7u, 10u, 9u, 10u) == 2u &&
      proc_shadow_ab_winner(3u, 4u, 4u, 4u) == 0u) ++pass;

  SkillBudgetPool pool{10000u, 6000u, 8u, 4u};
  if (pool.can_admit(3000u) && !pool.can_admit(5000u) &&
      proc_esp32_offload_eligible(6u, 8192u, false) &&
      !proc_esp32_offload_eligible(6u, 8192u, true)) ++pass;

  if (proc_ghanapatha_verify(0xAAu, 0xBBu, 0xAAu, 0xBBu) &&
      !proc_ghanapatha_verify(0xAAu, 0xBCu, 0xAAu, 0xBBu)) ++pass;

  if (proc_failure_class(0u) == 0u && proc_failure_class(3u) == 1u &&
      proc_failure_class(15u) == 2u && proc_failure_class(25u) == 3u &&
      proc_circuit_breaker(3u) && !proc_circuit_breaker(2u)) ++pass;

  if (proc_darwin_godel_eligible(0.90f, 0.85f, true, true) &&
      !proc_darwin_godel_eligible(0.90f, 0.85f, true, false) &&
      proc_skill_rank_score(0.9f, 0.8f, true) > proc_skill_rank_score(0.9f, 0.8f, false)) ++pass;

  ProcSnapshot8 snap; snap.add({1u, 0x10u, fp1, 2u, 10u});
  u32 c1 = proc_snapshot_checksum(snap);
  snap.entries[0].version = 3u;
  if (c1 != proc_snapshot_checksum(snap)) ++pass;

  ProcSkill arr[3] = {
    {1u, 1u, 10u, 9u, 2u, 1u, 1u, 1u},
    {2u, 2u, 10u, 3u, 2u, 1u, 1u, 0u},
    {3u, 3u, 10u, 8u, 2u, 1u, 1u, 0u}
  };
  if (proc_gc_evict_idx(arr, 3u) == 1) ++pass;

  ProcSkill dst{1u, 1u, 4u, 3u, 2u, 1u, 1u, 0u}, src{1u, 1u, 6u, 5u, 4u, 2u, 1u, 1u};
  proc_merge_duplicate_skill(dst, src);
  if (dst.runs == 10u && dst.wins == 8u && dst.version == 2u && dst.pinned == 1u &&
      proc_cross_device_sync_needed(1u, 2u, 1u, 2u) &&
      proc_audit_ok(true, true, true) && !proc_audit_ok(true, false, true)) ++pass;

  if (domain16_full_lock()) ++pass;

  std::printf("Phase 048 (D16-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
