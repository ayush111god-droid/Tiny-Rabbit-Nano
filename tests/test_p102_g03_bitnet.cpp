#include <cstdio>
#include "g03_bitnet_b158_packer.hpp"
using namespace tr::gluttony;
int main() {
  int pass = 0;
  const float w[4] = {1.0f, -1.0f, 0.0f, 2.0f};
  float g = bitnet_absmean_scale(w, 4u);
  if (g > 0.99f && g < 1.01f) ++pass;
  if (bitnet_quantize_trit(0.6f, g) == 1 && bitnet_quantize_trit(-0.6f, g) == -1 &&
      bitnet_quantize_trit(0.2f, g) == 0) ++pass;
  const i8 t1[5] = {-1, -1, -1, -1, -1}, t2[5] = {1, 1, 1, 1, 1};
  if (bitnet_pack_block5(t1) == 0u && bitnet_pack_block5(t2) == 242u) ++pass;
  const i8 t3[5] = {1, 0, -1, 1, -1}; i8 out[5]{};
  bitnet_unpack_block5(bitnet_pack_block5(t3), out);
  if (out[0]==1 && out[1]==0 && out[2]==-1 && out[3]==1 && out[4]==-1) ++pass;
  const i32 x[5] = {100, 50, 25, 10, 5};
  if (bitnet_ternary_dot(t3, x, 5u) == (100 - 25 + 10 - 5)) ++pass;
  auto h = make_bitnet_shard_hdr(3u, 500000u);
  if (bitnet_shard_hdr_valid(h) && h.packed_bytes == 100000u) ++pass;
  if (h.aligned_sd_bytes == 131072ULL) ++pass;
  auto h_bad = h; h_bad.packed_bytes = 99999u;
  if (!bitnet_shard_hdr_valid(h_bad)) ++pass;
  auto h_t0 = make_bitnet_shard_hdr(0u, 100u);
  if (!bitnet_shard_hdr_valid(h_t0)) ++pass;
  TeacherRoster5 r; r.init_default_3gib_each();
  if (r.charge_shard(h.teacher_id, h.aligned_sd_bytes) && r.slots[2].used_bytes == 131072ULL) ++pass;
  if (bitnet_absmean_scale(nullptr, 0u) > 0.0f) ++pass;
  if (g03_self_check()) ++pass;
  std::printf("Phase 102 (GLUTTONY G03 BitNet b1.58) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
