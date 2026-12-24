#include <cstdio>
#include "g01_teacher_roster.hpp"
using namespace tr::gluttony;
int main() {
  int pass = 0;
  TeacherRoster5 r; r.init_default_3gib_each();
  if (r.total_quota() == 15ULL * GIB && r.budget_valid()) ++pass;
  if (align_fat32_32k(1ULL) == 32768ULL && align_fat32_32k(32768ULL) == 32768ULL) ++pass;
  if (align_fat32_32k(32769ULL) == 65536ULL) ++pass;
  if (r.charge_shard(1u, 50000ULL) && r.slots[0].used_bytes == 65536ULL) ++pass;
  if (r.charge_shard(5u, 1ULL * GIB) && r.slots[4].used_bytes == 1ULL * GIB) ++pass;
  if (!r.charge_shard(0u, 1024ULL) && !r.charge_shard(6u, 1024ULL)) ++pass;
  if (!r.charge_shard(1u, 0ULL)) ++pass;
  if (!r.charge_shard(5u, 2ULL * GIB + 1ULL)) ++pass;
  if (r.charge_shard(5u, 2ULL * GIB) && r.slots[4].used_bytes == 3ULL * GIB) ++pass;
  if (r.total_used() == 3ULL * GIB + 65536ULL && r.budget_valid()) ++pass;
  r.slots[2].active = 0u;
  if (!r.charge_shard(3u, 4096ULL)) ++pass;
  if (g01_self_check()) ++pass;
  std::printf("Phase 100 (GLUTTONY G01 Roster) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
