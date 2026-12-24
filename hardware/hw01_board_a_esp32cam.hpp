#pragma once
#include <cstdint>
namespace tr::hw {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t;

// Phase 105 (HW-01): Board A (AI-Thinker ESP32-CAM) OV2640 + 4MB PSRAM + 1-bit SD_MMC
constexpr u32 BOARD_A_PSRAM_BYTES   = 4194304u; // 4 MB PSRAM
constexpr u32 BOARD_A_STRIP_MAX     = 524288u;  // 512 KB SHILPA-KITBASH strip buffer
constexpr u32 BOARD_A_UART_BAUD     = 115200u;  // 8N1 link to Board B
constexpr u32 SD_FAT32_CLUSTER_32K  = 32768u;
constexpr u64 SD_GLUTTONY_CAP_BYTES = 15ULL * 1024ULL * 1024ULL * 1024ULL;

struct BoardAConfig {
  u8 sd_1bit_mode=1u;         // MUST be 1-bit SD_MMC on AI-Thinker ESP32-CAM
  u8 ov2640_present=1u;
  u32 psram_bytes=BOARD_A_PSRAM_BYTES;
  u32 strip_buf_bytes=BOARD_A_STRIP_MAX;
  u32 uart_baud=BOARD_A_UART_BAUD;
  u32 sd_cluster_bytes=SD_FAT32_CLUSTER_32K;
  u64 gluttony_used_bytes=0ULL;
};
inline bool board_a_config_valid(const BoardAConfig& c) {
  return c.sd_1bit_mode == 1u && c.ov2640_present == 1u &&
         c.psram_bytes >= BOARD_A_PSRAM_BYTES &&
         c.strip_buf_bytes > 0u && c.strip_buf_bytes <= BOARD_A_STRIP_MAX &&
         c.strip_buf_bytes * 4u <= c.psram_bytes &&
         c.uart_baud == BOARD_A_UART_BAUD &&
         c.sd_cluster_bytes == SD_FAT32_CLUSTER_32K &&
         c.gluttony_used_bytes <= SD_GLUTTONY_CAP_BYTES;
}
// OV2640 frame strip planner: splits WxH RGB565 frame into strips <= 512 KB
inline u16 board_a_strips_needed(u16 width, u16 height, u8 bpp, u32 strip_buf_bytes) {
  if (width == 0u || height == 0u || bpp == 0u || strip_buf_bytes == 0u) return 0u;
  u32 row_bytes = u32(width) * u32(bpp);
  u32 rows_per_strip = strip_buf_bytes / row_bytes;
  if (rows_per_strip == 0u) return 0u;
  return u16((u32(height) + rows_per_strip - 1u) / rows_per_strip);
}
// Board A telemetry frame to Board B over 115200 8N1 UART
struct BoardATelemetry {
  u32 magic=0; u16 frame_seq=0, strips=0; u32 free_psram=0, crc=0;
};
inline u32 board_a_tel_crc(const BoardATelemetry& t) {
  return t.magic ^ (u32(t.frame_seq) << 16) ^ u32(t.strips) ^ t.free_psram;
}
inline BoardATelemetry make_board_a_telemetry(u16 seq, u16 strips, u32 free_psram) {
  BoardATelemetry t{0x41445242u, seq, strips, free_psram, 0u}; // "BRDA"
  t.crc = board_a_tel_crc(t); return t;
}
inline bool board_a_tel_valid(const BoardATelemetry& t) {
  return t.magic == 0x41445242u && t.strips > 0u && t.free_psram <= BOARD_A_PSRAM_BYTES &&
         t.crc == board_a_tel_crc(t);
}
inline bool hw01_self_check() {
  BoardAConfig cfg{};
  u16 st = board_a_strips_needed(1600u, 1200u, 2u, cfg.strip_buf_bytes); // UXGA RGB565
  auto tel = make_board_a_telemetry(1u, st, 3000000u);
  return board_a_config_valid(cfg) && st == 8u && board_a_tel_valid(tel);
}
} // namespace tr::hw
