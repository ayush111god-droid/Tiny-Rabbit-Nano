#include <cstdio>
#include "d13_mag_b2.hpp"
using namespace tr::d13;
int main() {
  int pass = 0;
  if (titans_mag_write_gate(700u, 500u, true)) ++pass;
  if (!titans_mag_write_gate(400u, 500u, true) && !titans_mag_write_gate(900u, 500u, false)) ++pass;
  MagRule g{10u, 2u, 0u, 0xAAAAu}, e{10u, 1u, 1u, 0xBBBBu};
  if (mag_apavada_resolve(g, e) == 0xBBBBu) ++pass;
  MagRule s2{10u, 5u, 0u, 0xCCCCu};
  if (mag_apavada_resolve(g, s2) == 0xCCCCu) ++pass;
  MagCipherSlot ok{1u, 0u, 1u, 1u}, zero_n{1u, 0u, 0u, 1u}, plain{1u, 0u, 1u, 0u};
  if (mag_cipher_slot_valid(ok)) ++pass;
  if (!mag_cipher_slot_valid(zero_n) && !mag_cipher_slot_valid(plain)) ++pass;
  if (mag_a_self_check()) ++pass;
  if (mag_b_self_check()) ++pass;
  std::printf("Phase 038 (D13-B) tests: %d/8 passed\n", pass);
  return (pass == 8) ? 0 : 1;
}
