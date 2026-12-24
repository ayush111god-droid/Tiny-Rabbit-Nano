#include <cstdio>
#include "c08_melakarta_ubrl.hpp"
using namespace tr::refinery;
int main() {
  int pass = 0;
  if (ref_abs(sulba_sqrt2() - 1.414215686) < 1e-6) ++pass;
  if (sulba_is_right_triple(5u, 12u, 13u) && !sulba_is_right_triple(5u, 12u, 14u)) ++pass;
  if (talamana_scale(100u, 8u, 5u) == 160u && talamana_scale(100u, 8u, 0u) == 0u) ++pass;
  if (pack_rgb565(255u, 0u, 0u) == 0xF800u && pack_rgb565(0u, 255u, 0u) == 0x07E0u) ++pass;
  if (kitbash_strip_fits_512kb(800u, 320u, 2u) && !kitbash_strip_fits_512kb(800u, 330u, 2u)) ++pass;
  if (kitbash_psram_fits_4mb(4194304u) && !kitbash_psram_fits_4mb(4194305u)) ++pass;
  if (fat32_align_32kb(1u) == 32768u && fat32_align_32kb(65536u) == 65536u) ++pass;
  if (katapayadi_decode(5u, 6u) == 65u && melakarta_chakra(65u) == 11u && melakarta_pos_in_chakra(65u) == 5u) ++pass;
  if (melakarta_chakra(0u) == 0u && melakarta_chakra(73u) == 0u) ++pass;
  auto h = make_ubrl_ref_header(9u, 10u, 65536u);
  if (ubrl_ref_header_valid(h)) ++pass;
  h.quality_tier = 5u;
  if (!ubrl_ref_header_valid(h)) ++pass;
  if (refinery_p094_lock()) ++pass;
  std::printf("Phase 094 (Refinery C07-C08) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
