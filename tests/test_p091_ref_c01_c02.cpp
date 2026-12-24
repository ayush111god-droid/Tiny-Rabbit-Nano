#include <cstdio>
#include "c02_pingala_chandas.hpp"
using namespace tr::refinery;
int main() {
  int pass = 0;
  if (mahesvara_group_mask(0u, 3u) == 0x0Fu && pratyahara_popcount(0x0Fu) == 4u) ++pass;
  if (mahesvara_group_mask(5u, 2u) == 0u) ++pass;
  AnuvrttiRule ar{2u, 1u, 0x0Cu, 1u};
  if (anuvrtti_resolve_flags(0x0Fu, ar) == 0x03u) ++pass;
  PaniniCandidate g{5u, 3u, 0u}, e{6u, 1u, 1u}, p{8u, 3u, 0u};
  if (apavada_select_winner(g, e) == 6u && apavada_select_winner(g, p) == 8u) ++pass;
  if (sandhi_vowel_coalesce(0u, 0u) == 5u && sandhi_vowel_coalesce(0u, 2u) == 4u) ++pass;
  KarakaFrame kf{1u, 2u, 0u, 0u, 3u, 0u};
  if (karaka_filled_roles(kf) == 3u) ++pass;
  if (pingala_uddista(pingala_nasta(25u, 8u), 8u) == 25u) ++pass;
  if (meru_prastara(10u, 4u) == 210u && meru_prastara(5u, 6u) == 0u) ++pass;
  const i8 w[5] = {1, -1, 0, 1, 0}; i8 d[5]{};
  u8 b = pack_5_trits(w); unpack_5_trits(b, d);
  if (b < 243u && w[0]==d[0] && w[1]==d[1] && w[2]==d[2] && w[3]==d[3] && w[4]==d[4]) ++pass;
  if (ternary_packed_bytes(501u) == 101u) ++pass;
  if (chamber01_self_check() && chamber02_self_check()) ++pass;
  if (refinery_p091_lock()) ++pass;
  std::printf("Phase 091 (Refinery C01-C02) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
