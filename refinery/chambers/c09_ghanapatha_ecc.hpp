#pragma once
#include <cstdint>
#include "c08_melakarta_ubrl.hpp"
namespace tr::refinery {
// Chamber 09 (P1201-P1350): Ghanapatha 13-Slot Vedic Recitation ECC
// P1201-P1250: Encode (a,b,c) -> [a,b, b,a, a,b,c, c,b,a, a,b,c]
inline void ghanapatha_encode_3(u16 a, u16 b, u16 c, u16 out[13]) {
  out[0]=a; out[1]=b; out[2]=b; out[3]=a;
  out[4]=a; out[5]=b; out[6]=c; out[7]=c;
  out[8]=b; out[9]=a; out[10]=a; out[11]=b; out[12]=c;
}
inline u16 majority_u16(const u16* vals, u8 n) {
  u16 best = vals[0]; u8 best_c = 0u;
  for (u8 i = 0u; i < n; ++i) {
    u8 c = 0u;
    for (u8 j = 0u; j < n; ++j) if (vals[j] == vals[i]) ++c;
    if (c > best_c) { best_c = c; best = vals[i]; }
  }
  return best;
}
// P1251-P1300: Majority-vote recovery tolerating up to 2 corrupted slots in a/b & 1 in c
inline void ghanapatha_recover_3(const u16 in[13], u16& a, u16& b, u16& c) {
  const u16 va[5] = {in[0], in[3], in[4], in[9], in[10]};
  const u16 vb[5] = {in[1], in[2], in[5], in[8], in[11]};
  const u16 vc[3] = {in[6], in[7], in[12]};
  a = majority_u16(va, 5u); b = majority_u16(vb, 5u); c = majority_u16(vc, 3u);
}
// P1301-P1330: Bidirectional FNV-1a sequence digest
inline u32 ghanapatha_bidir_hash(const u16* seq, u8 n) {
  u32 hf = 2166136261u, hr = 2166136261u;
  for (u8 i = 0u; i < n; ++i) {
    hf = (hf ^ u32(seq[i])) * 16777619u;
    hr = (hr ^ u32(seq[n - 1u - i])) * 16777619u;
  }
  return hf ^ (hr << 1u);
}
// P1331-P1350: Chamber 09 self-check
inline bool chamber09_self_check() {
  u16 buf[13]{}; ghanapatha_encode_3(101u, 202u, 303u, buf);
  buf[3] = 999u; buf[5] = 888u; buf[7] = 777u; // corrupt 3 slots (1 each)
  u16 a=0, b=0, c=0; ghanapatha_recover_3(buf, a, b, c);
  return a == 101u && b == 202u && c == 303u && ghanapatha_bidir_hash(buf, 13u) != 0u;
}
} // namespace tr::refinery
