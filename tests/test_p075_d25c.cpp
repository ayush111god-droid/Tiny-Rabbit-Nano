#include <cstdio>
#include "d25_ubrl_c2.hpp"
using namespace tr::d25;

int main() {
  int pass = 0;
  UbrlAuditRing8 log;
  log.record({1u, 2u, TIER_NORMAL, 0u, 0u, 50u});
  u32 h1 = ubrl_audit_checksum(log);
  log.record({2u, 1u, TIER_ULTRA, 0u, 0u, 90u});
  if (h1 != ubrl_audit_checksum(log) && log.count == 2u) ++pass;

  if (ubrl_cross_platform_parity_ok(h1, h1, h1) && !ubrl_cross_platform_parity_ok(h1, h1, h1 ^ 1u)) ++pass;

  if (ghanapatha_codec_roundtrip_ok(0xAAu, 0xAAu, 20.f, 30.f) &&
      ghanapatha_codec_roundtrip_ok(0xAAu, 0xBBu, 36.f, 30.f) &&
      !ghanapatha_codec_roundtrip_ok(0xAAu, 0xBBu, 25.f, 30.f)) ++pass;

  if (shilpa_strip_dma_safe(524288u, true) && !shilpa_strip_dma_safe(524289u, true) &&
      !shilpa_strip_dma_safe(1024u, false)) ++pass;

  if (darwin_godel_ubrl_upgrade(36.0f, 35.0f, 1000u, 1000u) &&
      darwin_godel_ubrl_upgrade(35.0f, 35.0f, 800u, 1000u) &&
      !darwin_godel_ubrl_upgrade(34.9f, 35.0f, 500u, 1000u)) ++pass;

  if (ubrl_vajra_media_gate(true, true, true) && !ubrl_vajra_media_gate(false, true, true)) ++pass;

  UbrlHealthSummary ok{9u, 0u, 3000u, 0u}, oom{9u, 0u, 4200u, 0u};
  if (ubrl_health_ok(ok) && !ubrl_health_ok(oom)) ++pass;

  if (ubrl_layer_progressive_ok(0x07Fu, TIER_NORMAL) &&
      !ubrl_layer_progressive_ok(0x00Fu, TIER_NORMAL) &&
      ubrl_layer_progressive_ok(0x1FFu, TIER_ULTRA)) ++pass;

  if (ubrl_audio_vad_trigger(5.f, 20.f, true) && ubrl_audio_vad_trigger(25.f, 20.f, false) &&
      !ubrl_audio_vad_trigger(5.f, 20.f, false)) ++pass;

  if (domain25_full_lock()) ++pass;

  std::printf("Phase 075 (D25-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
