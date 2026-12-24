#pragma once
#include <cstdint>
namespace tr::gluttony {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// Phase 100 (G01): 5-Model GLUTTONY Teacher Roster & 15 GiB FAT32 Partition Budgeter
constexpr u8  TEACHER_COUNT       = 5u;
constexpr u64 GIB                 = 1024ULL * 1024ULL * 1024ULL;
constexpr u64 SD_GLUTTONY_CAP     = 15ULL * GIB;   // 15 GiB hard cap on 64GB FAT32 SD
constexpr u64 SD_USABLE_TOTAL     = 63995019264ULL;// ~59.6 GiB usable on 64GB microSD
constexpr u32 FAT32_CLUSTER_BYTES = 32768u;        // 32 KB clusters

enum class TeacherRole : u8 {
  REASONING=1, CODING=2, MATHEMATICS=3, MULTIMODAL_UBRL=4, PRAMANA_CRITIC=5
};
struct TeacherSlot {
  u8 id=0; TeacherRole role=TeacherRole::REASONING;
  u64 quota_bytes=0, used_bytes=0; u16 min_pramana_pm=850u; u8 active=0;
};
inline u64 align_fat32_32k(u64 bytes) {
  return ((bytes + FAT32_CLUSTER_BYTES - 1ULL) / FAT32_CLUSTER_BYTES) * FAT32_CLUSTER_BYTES;
}
struct TeacherRoster5 {
  TeacherSlot slots[TEACHER_COUNT]{};
  void init_default_3gib_each() {
    for (u8 i = 0u; i < TEACHER_COUNT; ++i) {
      slots[i] = TeacherSlot{u8(i + 1u), TeacherRole(i + 1u), 3ULL * GIB, 0ULL, 850u, 1u};
    }
  }
  u64 total_quota() const {
    u64 s = 0ULL; for (u8 i = 0u; i < TEACHER_COUNT; ++i) s += slots[i].quota_bytes;
    return s;
  }
  u64 total_used() const {
    u64 s = 0ULL; for (u8 i = 0u; i < TEACHER_COUNT; ++i) s += slots[i].used_bytes;
    return s;
  }
  bool budget_valid() const {
    return total_quota() <= SD_GLUTTONY_CAP && total_used() <= SD_GLUTTONY_CAP &&
           SD_GLUTTONY_CAP < SD_USABLE_TOTAL;
  }
  bool charge_shard(u8 teacher_id, u64 raw_bytes) {
    if (teacher_id < 1u || teacher_id > TEACHER_COUNT || raw_bytes == 0ULL) return false;
    auto& sl = slots[teacher_id - 1u];
    if (!sl.active) return false;
    u64 aligned = align_fat32_32k(raw_bytes);
    if (sl.used_bytes + aligned > sl.quota_bytes) return false;
    if (total_used() + aligned > SD_GLUTTONY_CAP) return false;
    sl.used_bytes += aligned; return true;
  }
};
inline bool g01_self_check() {
  TeacherRoster5 r; r.init_default_3gib_each();
  return r.total_quota() == SD_GLUTTONY_CAP && r.budget_valid() &&
         r.charge_shard(1u, 100000ULL) && r.slots[0].used_bytes == 131072ULL;
}
} // namespace tr::gluttony
