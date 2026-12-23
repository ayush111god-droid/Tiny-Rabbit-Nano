#pragma once
#include <cstdint>
#include "d13_mag_c1.hpp"
namespace tr::d13 {
// D13P51-P52: Monotonic vault nonce & keyed 32-bit integrity MAC tag
struct MagVaultNonce {
  u32 epoch=1, ctr=0;
  u64 next() { return (u64(epoch) << 32u) | u64(++ctr); }
};
inline u32 mag_keyed_tag(const u8* d, u32 n, u32 key) {
  u32 h = 2166136261u ^ key;
  for (u32 i=0;i<n;++i) { h ^= d[i]; h *= 16777619u; }
  return h ^ (key >> 16u);
}
// D13P53-P54: 8-slot audit ring & instant "forget X" sweep
struct MagAuditRing8 {
  u32 atom[8]{}; u8 op[8]{}; u8 wr=0, cnt=0;
  void log(u8 o, u32 id) { u8 s=wr++&7u; op[s]=o; atom[s]=id; if (cnt<8u) ++cnt; }
  u8 last_op() const { return cnt ? op[(wr-1u)&7u] : 0u; }
};
inline u32 mag_forget_sweep(u32* keys, u32 n, u32 target_key) {
  u32 wiped=0;
  for (u32 i=0;i<n;++i) if (keys[i]==target_key) { keys[i]=0u; ++wiped; }
  return wiped;
}
// D13P55-P57: Context fit score, cold restore budget & DARWIN-GODEL skill hook
inline float mag_context_fit(float topic_sim, float recency, float strength) {
  return 0.60f * topic_sim + 0.25f * recency + 0.15f * strength;
}
inline bool mag_cold_restore_fits(u32 atoms, u32 bytes_per_atom, u32 max_bytes) {
  return u64(atoms) * u64(bytes_per_atom) <= u64(max_bytes);
}
inline bool mag_darwin_promote_ready(u32 uses, u32 win_rate_pm) {
  return uses >= 10u && win_rate_pm >= 850u;
}
// D13P58-P59: "TRML" 16B MAG 60 lock header & IEEE CRC-32
struct MagLockHdr {
  u32 magic=0x4C4D5254u; u16 ver=1, planes=10; u32 atoms=0, crc=0;
  bool valid() const { return magic==0x4C4D5254u && ver>=1u && planes==10u; }
};
inline u32 mag_crc32(const u8* d, u32 n) {
  u32 c=0xFFFFFFFFu;
  for (u32 i=0;i<n;++i) {
    c^=d[i];
    for (int b=0;b<8;++b) c=(c&1u)?((c>>1u)^0xEDB88320u):(c>>1u);
  }
  return ~c;
}
// D13P60: Domain 13 (MAG 60) full lock self-test
inline bool domain13_full_lock() {
  u16 st[2]={1000, 1000}; mag_decay_sweep(st, 2u, 1u, 500u);
  u32 ks[3]={7u, 9u, 7u}; u32 w = mag_forget_sweep(ks, 3u, 7u);
  const u8 tag[4]={'T','R','M','L'};
  MagLockHdr hdr; hdr.atoms=60u; hdr.crc=mag_crc32(tag, 4u);
  return catuskoti_merge(Catuskoti::TRUE, Catuskoti::FALSE)==Catuskoti::BOTH &&
         st[0]==1000u && st[1]==500u && w==2u && mag_darwin_promote_ready(12u, 900u) &&
         hdr.valid() && hdr.crc!=0u;
}
} // namespace tr::d13
