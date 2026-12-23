#pragma once
#include <cstdint>
#include "d16_proc_c1.hpp"
namespace tr::d16 {
// D16P51-P52: Serializable 8-skill snapshot & FNV-1a checksum
struct ProcSnapshotEntry { u32 id, trigger_hash, fingerprint; u16 version, runs; };
struct ProcSnapshot8 {
  ProcSnapshotEntry entries[8]{}; u8 count=0;
  bool add(const ProcSnapshotEntry& e) {
    if (count >= 8u) return false;
    entries[count++] = e; return true;
  }
};
inline u32 proc_snapshot_checksum(const ProcSnapshot8& snap) {
  u32 h = 2166136261u;
  for (u8 i=0; i<snap.count; ++i) {
    h ^= snap.entries[i].id; h *= 16777619u;
    h ^= snap.entries[i].fingerprint; h *= 16777619u;
    h ^= (u32(snap.entries[i].version) << 16) | u32(snap.entries[i].runs); h *= 16777619u;
  }
  return h;
}
// D16P53-P56: GC eviction picker, duplicate merge, cross-device sync & audit gate
inline int proc_gc_evict_idx(const ProcSkill* slots, u8 n) {
  int best = -1; float low_sr = 2.f;
  for (u8 i=0; i<n; ++i) {
    if (!slots[i].active || slots[i].pinned) continue;
    float sr = proc_success_rate(slots[i]);
    if (best < 0 || sr < low_sr) { best = int(i); low_sr = sr; }
  }
  return best;
}
inline void proc_merge_duplicate_skill(ProcSkill& dst, const ProcSkill& src) {
  dst.runs += src.runs; dst.wins += src.wins;
  if (src.version > dst.version) { dst.version = src.version; dst.step_count = src.step_count; }
  if (src.pinned) dst.pinned = 1u;
}
inline bool proc_cross_device_sync_needed(u32 loc_h, u32 rem_h, u32 loc_v, u32 rem_v) {
  return loc_h != rem_h && rem_v > loc_v;
}
inline bool proc_audit_ok(bool safety_ok, bool chain_ok, bool circuit_closed) {
  return safety_ok && chain_ok && circuit_closed;
}
// D16P57-P60: "TRPL" lock header, validator & Domain 16 full 60/60 lock
struct ProcLockHeader { u32 magic, ver, parts_locked, checksum; };
inline ProcLockHeader make_proc_lock_header(u32 parts, u32 snap_hash) {
  return ProcLockHeader{0x4C505254u, 1u, parts, snap_hash ^ (parts * 2654435761u)};
}
inline bool proc_lock_header_valid(const ProcLockHeader& h, u32 snap_hash) {
  return h.magic == 0x4C505254u && h.ver == 1u && h.parts_locked == 60u &&
         h.checksum == (snap_hash ^ (h.parts_locked * 2654435761u));
}
inline bool domain16_full_lock() {
  ProcSnapshot8 snap;
  u32 fp = proc_skill_fingerprint(proc_trigger_hash("sync_sd"), 4u, 2u, 0b11u);
  snap.add({1u, proc_trigger_hash("sync_sd"), fp, 2u, 10u});
  u32 sh = proc_snapshot_checksum(snap);
  ProcLockHeader hdr = make_proc_lock_header(60u, sh);
  return proc_a_self_check() && proc_b_self_check() &&
         proc_esp32_offload_eligible(4u, 4096u, false) &&
         proc_darwin_godel_eligible(0.92f, 0.85f, true, true) &&
         proc_lock_header_valid(hdr, sh);
}
} // namespace tr::d16
