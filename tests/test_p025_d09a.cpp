#include <cstdio>
#include <cmath>
#include "d09_gpu_a2.hpp"
using namespace tr::d09;

int main() {
  int pass = 0;
  auto g = calc_dispatch(100u, 33u, 1u, 16u, 16u, 1u);
  auto wg = choose_wg_2d(32u, 256u);
  if (g.gx == 7u && g.gy == 3u && wg.wx == 16u && wg.wy == 16u) ++pass;

  if (shared_padded_stride(32u, 32u) == 33u && shared_padded_stride(30u, 32u) == 30u &&
      std::fabs(gpu_occupancy(4096u, 16384u, 8u) - 0.5f) < 1e-4f) ++pass;

  GpuCaps vk{true, true, true, 32, 256, 32768, 2048};
  if (should_offload_gpu(vk, 1e6f, 10.f, 500.f, 20.f) &&
      !should_offload_gpu(vk, 100.f, 10.f, 500.f, 20.f)) ++pass;

  CmdRing16 cr; GpuCmd out{}; cr.push({1u, 4u, 4u, 0u, 1u, 2u});
  if (cr.pop(out) && out.op == 1u && out.gx == 4u && !cr.pop(out)) ++pass;

  if (staging_splits(10000u, 4096u) == 3u && ballot_count32(0xF0F0u) == 8u &&
      align_ssbo_256(1u) == 256u && align_ssbo_256(512u) == 512u) ++pass;

  const float w[4]={1.f, 2.f, 3.f, 4.f}; float sh[4]{};
  wave4_shuffle_xor(w, sh, 1u);
  if (wave4_sum(w) == 10.f && wave4_max(w) == 4.f && sh[0] == 2.f && sh[1] == 1.f) ++pass;

  const float A[4]={1,2, 3,4}, B[4]={2,0, 1,2}; float C[4]{};
  gpu_gemm_ref(A, B, C, 2u, 2u, 2u);
  if (C[0]==4.f && C[1]==4.f && C[2]==10.f && C[3]==8.f) ++pass;

  const u8 pk[1] = {0x4Du}; const float xv[4]={10.f, 4.f, 99.f, 2.f};
  if (std::fabs(gpu_bitnet2_dot_ref(pk, xv, 1u, 0.5f) - 4.f) < 1e-4f) ++pass;

  FenceTracker ft; ft.on_submit(); ft.on_submit(); ft.on_submit();
  bool full = !ft.can_submit(); ft.on_complete();
  if (full && ft.can_submit() && vram_allows(1024u, 512u, 2048u) &&
      shader_spec_hash(1,16,16,0) != shader_spec_hash(2,16,16,0) &&
      gpu_thermal_duty(85.f) == 0.f && std::fabs(calc_tflops(1000000u, 1000u) - 1.f) < 1e-4f) ++pass;

  if (gpu_a_self_check()) ++pass;

  std::printf("Phase 025 (D09-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
