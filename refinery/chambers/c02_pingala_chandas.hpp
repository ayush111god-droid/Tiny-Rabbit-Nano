#pragma once
#include <cstdint>
#include "c01_panini_astadhyayi.hpp"
namespace tr::refinery {
// Chamber 02 (P0151-P0300): Pingala Chandahsastram Binary & Ternary Packing
// P0151-P0180: Nasta (1-based index -> n-bit meter) & Uddista (meter -> 1-based index)
inline u32 pingala_nasta(u32 idx1, u8 n_bits) {
  if (idx1 == 0u || n_bits == 0u || n_bits > 24u) return 0u;
  return (idx1 - 1u) & ((1u << n_bits) - 1u);
}
inline u32 pingala_uddista(u32 bits, u8 n_bits) {
  if (n_bits == 0u || n_bits > 24u) return 0u;
  return (bits & ((1u << n_bits) - 1u)) + 1u;
}
// P0181-P0210: Meru-Prastara (Pascal triangle) C(n, k) exact u32
inline u32 meru_prastara(u8 n, u8 k) {
  if (k > n) return 0u;
  if (k > n - k) k = u8(n - k);
  u64 res = 1u;
  for (u8 i = 1u; i <= k; ++i) res = (res * u64(n - k + i)) / u64(i);
  return u32(res);
}
// P0211-P0250: Base-3 BitNet b1.58 ternary packer (5 trits in {-1,0,+1} -> 1 byte, 3^5=243)
inline u8 pack_5_trits(const i8 t[5]) {
  u8 acc = 0u, p = 1u;
  for (u8 i = 0u; i < 5u; ++i) {
    u8 d = u8(t[i] < 0 ? 0u : (t[i] > 0 ? 2u : 1u));
    acc = u8(acc + d * p);
    p = u8(p * 3u);
  }
  return acc;
}
inline void unpack_5_trits(u8 byte, i8 out[5]) {
  u8 v = byte;
  for (u8 i = 0u; i < 5u; ++i) {
    u8 d = u8(v % 3u); v = u8(v / 3u);
    out[i] = i8(int(d) - 1);
  }
}
// P0251-P0280: Compression ratio estimator (16-bit FP16 -> 1.6-bit packed ternary)
inline u32 ternary_packed_bytes(u32 n_weights) { return (n_weights + 4u) / 5u; }
// P0281-P0300: Chamber 02 self-check & Phase 091 combined lock
inline bool chamber02_self_check() {
  u32 bits = pingala_nasta(11u, 6u);
  if (pingala_uddista(bits, 6u) != 11u) return false;
  if (meru_prastara(6u, 3u) != 20u) return false;
  const i8 in[5] = {-1, 0, 1, -1, 1}; i8 out[5]{};
  u8 packed = pack_5_trits(in); unpack_5_trits(packed, out);
  for (u8 i = 0u; i < 5u; ++i) if (in[i] != out[i]) return false;
  return packed < 243u && ternary_packed_bytes(1000u) == 200u;
}
inline bool refinery_p091_lock() { return chamber01_self_check() && chamber02_self_check(); }
} // namespace tr::refinery
