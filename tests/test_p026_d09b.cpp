#include <cstdio>
#include <cmath>
#include "d09_gpu_b2.hpp"
using namespace tr::d09;

int main() {
  int pass = 0;
  GpuSubAllocator sa{1024, 0}; u64 o1=0, o2=0;
  if (sa.alloc(100, o1) && sa.alloc(100, o2) && o1 == 0u && o2 == 256u && sa.free_bytes() == 668u) ++pass;

  PipelineCache16 pc; pc.put(0x1234u, 7u);
  if (pc.find(0x1234u) == 7 && pc.find(0x9999u) == -1 && pc.hits == 1u && pc.misses == 1u) ++pass;

  if (needs_barrier(3u, 3u, 5u, 6u) && !needs_barrier(3u, 1u, 2u, 4u) &&
      sizeof(PushConst32) == 32u && gpu_layer_offload_count(24u, 600u, 50u) == 12u) ++pass;

  const float q[2]={1.f, 0.f}, K[4]={1.f,0.f, 0.f,1.f}, V[4]={2.f,0.f, 0.f,2.f}; float out[2]{};
  gpu_flash_attn_ref(q, K, V, out, 2u, 2u);
  if (out[0] > out[1] && out[0] > 1.f) ++pass;

  // LoRA: x=[1,2], A=[[1,1]], B=[[2],[3]], scale=0.5 -> mid=3 -> y += [3, 4.5]
  const float x[2]={1.f,2.f}, A[2]={1.f,1.f}, B[2]={2.f,3.f}; float y[2]={1.f, 1.f};
  gpu_lora_add_ref(x, A, B, y, 2u, 1u, 2u, 0.5f);
  if (std::fabs(y[0] - 4.f) < 1e-4f && std::fabs(y[1] - 5.5f) < 1e-4f) ++pass;

  if (shared_mem_fits(16, 16, 16, 4, 4096) && can_merge_dispatches(5u, 5u, false) &&
      select_gpu_queue(true, true) == GpuQueue::TRANSFER) ++pass;

  if (std::fabs(f16_to_f32(f32_to_f16(1.5f)) - 1.5f) < 1e-3f &&
      std::fabs(f16_to_f32(f32_to_f16(-0.25f)) + 0.25f) < 1e-3f) ++pass;

  AsyncTransferRing8 tr; for (int i=0;i<6;++i) tr.enqueue(256u);
  bool sync = tr.sync_needed(); tr.complete();
  if (sync && !tr.sync_needed() && std::fabs(gpu_ticks_to_us(100, 1100, 10.f) - 10.f) < 1e-4f &&
      power_cap_wg(64u, 400u) == 16u) ++pass;

  const float ga[2]={1.001f, 2.f}, ca[2]={1.f, 2.f};
  if (std::fabs(coalesce_efficiency(4u, 8u) - 0.5f) < 1e-4f &&
      classify_gpu_fallback(true, true, 0.f, true) == GpuFallback::THERMAL &&
      gpu_verify_parity(ga, ca, 2u, 0.01f) && !gpu_verify_parity(ga, ca, 2u, 0.0001f)) ++pass;

  if (gpu_b_self_check()) ++pass;

  std::printf("Phase 026 (D09-B) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
