#pragma once
#include <cstdint>
#include "d28_safe_b1.hpp"
namespace tr::d28 {
// D28P31-P33: 8-slot power-loss safe WAL journal
struct WalEntry { u32 seq=0, state_hash=0; u8 committed=0; };
struct SafeWalRing8 {
  WalEntry w[8]{}; u8 count=0;
  bool append(const WalEntry& e) { if (count >= 8u) return false; w[count++] = e; return true; }
  u32 latest_committed_hash() const {
    for (u8 i = count; i > 0u; --i) if (w[i - 1u].committed) return w[i - 1u].state_hash;
    return 0u;
  }
};
// D28P34-P38: Atomic swap verify, degraded mode, graceful shutdown & backoff cap
inline bool atomic_checkpoint_swap_ok(u32 tmp_crc, u32 expected_crc, bool fsync_done) {
  return fsync_done && tmp_crc != 0u && tmp_crc == expected_crc;
}
inline bool degraded_mode_safe(bool core_ok, bool voice_ok, bool cam_ok) {
  return core_ok && (voice_ok || cam_ok);
}
inline bool graceful_shutdown_ok(bool wal_flushed, bool actuators_zeroed) {
  return wal_flushed && actuators_zeroed;
}
// D28P39-P40: D28-B self-check
inline bool safe_b_self_check() {
  u32 voted = 0u;
  return tmr_vote_u32(42u, 42u, 99u, voted) && voted == 42u &&
         cluster_quorum_alive(2u, 3u) && board_b_radio_isolated(false, false);
}
} // namespace tr::d28
