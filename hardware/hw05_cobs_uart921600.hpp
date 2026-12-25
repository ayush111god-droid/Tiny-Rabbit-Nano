#pragma once
#include <cstdint>
#include <cstddef>
namespace tr::hw05 {
inline constexpr uint32_t kInterBoardBaud = 921600;
inline constexpr uint8_t  kMaxRetries = 3;
inline uint16_t crc16_ccitt(const uint8_t* d, size_t n) {
 uint16_t c = 0xFFFF;
 for (size_t i = 0; i < n; ++i) {
  c ^= uint16_t(d[i]) << 8;
  for (int b = 0; b < 8; ++b) c = (c & 0x8000) ? uint16_t((c << 1) ^ 0x1021) : uint16_t(c << 1);
 }
 return c;
}
inline size_t cobs_encode(const uint8_t* in, size_t len, uint8_t* out) {
 size_t ri = 0, wi = 1, ci = 0; uint8_t code = 1;
 while (ri < len) {
  if (in[ri] == 0) { out[ci] = code; ci = wi++; code = 1; }
  else { out[wi++] = in[ri]; if (++code == 0xFF) { out[ci] = code; ci = wi++; code = 1; } }
  ++ri;
 }
 out[ci] = code; out[wi++] = 0x00; return wi;
}
inline size_t cobs_decode(const uint8_t* in, size_t len, uint8_t* out) {
 size_t ri = 0, wi = 0;
 while (ri < len && in[ri] != 0x00) {
  uint8_t code = in[ri++];
  if (ri + code - 1 > len) return 0;
  for (uint8_t i = 1; i < code; ++i) out[wi++] = in[ri++];
  if (code < 0xFF && ri < len && in[ri] != 0x00) out[wi++] = 0x00;
 }
 return wi;
}
}
