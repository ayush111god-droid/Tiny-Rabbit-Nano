#pragma once
#include <cstdint>
#include "g02_pramana_corpus_filter.hpp"
namespace tr::gluttony {
using i8 = std::int8_t; using i64 = std::int64_t;
// Phase 102 (G03): BitNet b1.58 Absmean Ternary Quantizer & Base-3 FAT32 Shard Packer
inline float b158_abs(float v) { return v < 0.0f ? -v : v; }
inline float bitnet_absmean_scale(const float* w, u32 n) {
  if (!w || n == 0u) return 1e-6f;
  float s = 0.0f;
  for (u32 i = 0u; i < n; ++i) s += b158_abs(w[i]);
  float g = s / float(n);
  return g > 1e-6f ? g : 1e-6f;
}
inline i8 bitnet_quantize_trit(float w, float gamma) {
  float r = w / (gamma > 1e-6f ? gamma : 1e-6f);
  if (r >= 0.5f) return 1;
  if (r <= -0.5f) return -1;
  return 0;
}
inline u8 bitnet_pack_block5(const i8 t[5]) {
  u8 acc = 0u, p = 1u;
  for (u8 i = 0u; i < 5u; ++i) {
    u8 d = u8(t[i] < 0 ? 0u : (t[i] > 0 ? 2u : 1u));
    acc = u8(acc + d * p); p = u8(p * 3u);
  }
  return acc;
}
inline void bitnet_unpack_block5(u8 b, i8 out[5]) {
  for (u8 i = 0u; i < 5u; ++i) {
    out[i] = i8(int(b % 3u) - 1); b = u8(b / 3u);
  }
}
// Multiplication-free BitNet ternary dot product (add/sub only!)
inline i64 bitnet_ternary_dot(const i8* w_trits, const i32* x, u32 n) {
  i64 acc = 0;
  for (u32 i = 0u; i < n; ++i) {
    if (w_trits[i] > 0) acc += i64(x[i]);
    else if (w_trits[i] < 0) acc -= i64(x[i]);
  }
  return acc;
}
struct BitNetShardHeader {
  u32 magic=0; u8 teacher_id=0; u32 n_weights=0, packed_bytes=0; u64 aligned_sd_bytes=0; u32 crc=0;
};
inline u32 b158_hdr_crc(const BitNetShardHeader& h) {
  return h.magic ^ u32(h.teacher_id) ^ h.n_weights ^ (h.packed_bytes << 1u) ^ u32(h.aligned_sd_bytes);
}
inline BitNetShardHeader make_bitnet_shard_hdr(u8 teacher_id, u32 n_weights) {
  u32 pb = (n_weights + 4u) / 5u;
  BitNetShardHeader h{0x38353142u, teacher_id, n_weights, pb, align_fat32_32k(pb + 32ULL), 0u};
  h.crc = b158_hdr_crc(h); return h;
}
inline bool bitnet_shard_hdr_valid(const BitNetShardHeader& h) {
  return h.magic == 0x38353142u && h.teacher_id >= 1u && h.teacher_id <= TEACHER_COUNT &&
         h.n_weights > 0u && h.packed_bytes == (h.n_weights + 4u) / 5u && h.crc == b158_hdr_crc(h);
}
inline bool g03_self_check() {
  const float fw[5] = {0.9f, -0.8f, 0.05f, 0.7f, -0.95f};
  float g = bitnet_absmean_scale(fw, 5u);
  i8 t[5]{}, u[5]{};
  for (u8 i = 0u; i < 5u; ++i) t[i] = bitnet_quantize_trit(fw[i], g);
  u8 pk = bitnet_pack_block5(t); bitnet_unpack_block5(pk, u);
  const i32 x[5] = {10, 20, 30, 40, 50};
  auto hdr = make_bitnet_shard_hdr(2u, 100000u);
  return pk < 243u && t[0]==1 && t[1]==-1 && t[2]==0 && u[4]==-1 &&
         bitnet_ternary_dot(u, x, 5u) == -20 && bitnet_shard_hdr_valid(hdr);
}
} // namespace tr::gluttony
