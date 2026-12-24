#pragma once
#include <cstdint>
#include "hw03_board_c_vc02_safety.hpp"
namespace tr::hw {
// Phase 108 (HW-04): Tiny Rabbit : Nano v3.1 GRAND MASTER RELEASE LOCK (108/108)
struct V31ReleaseCert {
  u32 magic=0; u8 ver_major=0, ver_minor=0, phases_locked=0;
  u8 l1_domains=0, l2_chambers=0, dg_locked=0, gluttony_teachers=0, esp32_boards=0;
  u16 l1_parts=0, l2_parts=0; u8 spi_safe=0; u32 crc=0;
};
inline u32 v31_cert_crc(const V31ReleaseCert& c) {
  u32 h = 2166136261u ^ c.magic; h *= 16777619u;
  h ^= (u32(c.ver_major) << 24) | (u32(c.ver_minor) << 16) | (u32(c.phases_locked) << 8) | u32(c.l1_domains);
  h *= 16777619u;
  h ^= (u32(c.l2_chambers) << 24) | (u32(c.dg_locked) << 16) | (u32(c.gluttony_teachers) << 8) | u32(c.esp32_boards);
  h *= 16777619u;
  h ^= (u32(c.l1_parts) << 16) | u32(c.l2_parts); h *= 16777619u;
  h ^= u32(c.spi_safe); h *= 16777619u;
  return h;
}
inline V31ReleaseCert make_v31_release_cert(bool l1_ok, bool l2_ok, bool dg_ok, bool gl_ok,
                                            const BoardAConfig& a, const BoardBConfig& b, const BoardCConfig& c) {
  u8 boards = u8((board_a_config_valid(a) ? 1u : 0u) +
                 (board_b_config_valid(b) ? 1u : 0u) +
                 (board_c_config_valid(c) ? 1u : 0u));
  V31ReleaseCert cert{
    0x31335254u, 3u, 1u, u8((l1_ok && l2_ok && dg_ok && gl_ok && boards == 3u) ? 108u : 0u),
    u8(l1_ok ? 30u : 0u), u8(l2_ok ? 12u : 0u), u8(dg_ok ? 1u : 0u), u8(gl_ok ? 5u : 0u), boards,
    u16(l1_ok ? 1800u : 0u), u16(l2_ok ? 1800u : 0u), u8(spi_external_safe(c) ? 1u : 0u), 0u
  };
  cert.crc = v31_cert_crc(cert);
  return cert;
}
inline bool v31_release_cert_valid(const V31ReleaseCert& c) {
  return c.magic == 0x31335254u && c.ver_major == 3u && c.ver_minor == 1u &&
         c.phases_locked == 108u && c.l1_domains == 30u && c.l1_parts == 1800u &&
         c.l2_chambers == 12u && c.l2_parts == 1800u && c.dg_locked == 1u &&
         c.gluttony_teachers == 5u && c.esp32_boards == 3u && c.spi_safe == 1u &&
         c.crc == v31_cert_crc(c);
}
inline bool cluster_3board_all_locked() {
  return hw01_self_check() && hw02_self_check() && hw03_self_check();
}
} // namespace tr::hw
