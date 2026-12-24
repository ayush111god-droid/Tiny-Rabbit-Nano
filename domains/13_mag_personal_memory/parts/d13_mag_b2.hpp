#pragma once
#include <cstdint>
#include "d13_mag_b1.hpp"
namespace tr::d13 {
struct MagCipherSlot { std::uint32_t key_slot=0, nonce_hi=0, nonce_lo=0; std::uint8_t encrypted=0; };
inline bool mag_cipher_slot_valid(const MagCipherSlot& s) {
  return s.encrypted == 1u && s.key_slot != 0u && (s.nonce_hi != 0u || s.nonce_lo != 0u);
}
inline bool mag_b_self_check() {
  MagRule g{1u, 1u, 0u, 0x1111u}, e{1u, 1u, 1u, 0x2222u};
  MagCipherSlot cs{1u, 0u, 42u, 1u};
  return titans_mag_write_gate(600u, 400u, true) && !titans_mag_write_gate(600u, 400u, false) &&
         mag_apavada_resolve(g, e) == 0x2222u && mag_cipher_slot_valid(cs) && mag_a_self_check();
}
} // namespace tr::d13
