#include <cstdio>
#include <cmath>
#include "d25_ubrl_a2.hpp"
using namespace tr::d25;

int main() {
  int pass = 0;
  UbrlPacketHdr ok{UBRL_MAGIC, 8u, 2u, TIER_ULTRA, 0u, 4096u, 0u};
  UbrlPacketHdr bad{UBRL_MAGIC, 9u, 2u, TIER_ULTRA, 0u, 4096u, 0u};
  if (ubrl_hdr_valid(ok) && !ubrl_hdr_valid(bad)) ++pass;

  if (ubrl_layer_mask_for_tier(TIER_DRAFT) == 0x00Fu &&
      ubrl_layer_mask_for_tier(TIER_NORMAL) == 0x07Fu &&
      ubrl_layer_mask_for_tier(TIER_ULTRA) == 0x1FFu) ++pass;

  const u8 buf[4] = {1u, 2u, 3u, 4u};
  if (ubrl_packet_digest(buf, 4u) != 0u && ubrl_tier_max_bytes(TIER_NORMAL) == 32768u) ++pass;

  if (ubrl_modality_sync_ok(1000u, 1030u, 40u) && !ubrl_modality_sync_ok(1000u, 1060u, 40u)) ++pass;

  if (melakarta_raga_index(4u, 4u) == 29u && melakarta_raga_index(12u, 0u) == 0u &&
      katapayadi_fold_mod10(29u) == 9u) ++pass;

  UbrlMux8 mux;
  mux.add({1u, 0u, TIER_DRAFT, 0x00Fu, 100u, 512u});
  mux.add({2u, 2u, TIER_NORMAL, 0x07Fu, 110u, 4096u});
  if (mux.count == 2u && mux.total_bytes() == 4608u && mux.has_modality(2u) && !mux.has_modality(3u)) ++pass;

  if (shilpa_talamana_ratio_ok(640u, 480u, 4u, 3u, 5u) &&
      !shilpa_talamana_ratio_ok(640u, 360u, 4u, 3u, 5u)) ++pass;

  if (ov2640_frame_bytes(320u, 240u, 2u) == 153600u &&
      vc02_audio_frame_bytes(16000u, 20u, 2u) == 640u) ++pass;

  const i32 va[4] = {3, 4, 0, 0}, vb[4] = {6, 8, 0, 0};
  if (std::fabs(ubrl_crossmodal_cosine(va, vb) - 1.f) < 1e-4f) ++pass;

  if (ubrl_a_self_check()) ++pass;

  std::printf("Phase 073 (D25-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
