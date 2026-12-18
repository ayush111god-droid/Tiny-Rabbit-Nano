#include <cstdio>
#include <cmath>
#include "d09_gpu_c2.hpp"
using namespace tr::d09;

int main() {
  int pass = 0;
  VkSpecConst4 sc1{64,1,1,32}, sc2{128,1,1,32};
  if (sc1.hash() != sc2.hash()) ++pass;

  const float lanes[4]={1.f, 5.f, -2.f, 4.f};
  if (std::fabs(sg_reduce_sum(lanes, 4u) - 8.f) < 1e-4f &&
      std::fabs(sg_reduce_max(lanes, 4u) - 5.f) < 1e-4f) ++pass;

  const int8_t W[4]={1, -1, 1, 0}; const float x[2]={4.f, 2.f}; float y[2]{};
  gpu_bitnet_gemv_ref(W, x, y, 2u, 2u, 0.5f);
  if (std::fabs(y[0] - 1.f) < 1e-4f && std::fabs(y[1] - 2.f) < 1e-4f) ++pass;

  const float rx[2]={3.f, 4.f}, rw[2]={1.f, 1.f}; float ry[2]{};
  gpu_rmsnorm_ref(rx, rw, ry, 2u, 0.f);
  float inv = 1.f / std::sqrt(12.5f);
  if (std::fabs(ry[0] - 3.f*inv) < 1e-4f && std::fabs(ry[1] - 4.f*inv) < 1e-4f) ++pass;

  float rq[2]={1.f, 0.f}; gpu_rope_apply_ref(rq, 2u, 1.5707963f);
  const float g[2]={0.f, 0.f}, u[2]={2.f, 4.f}; float sy[2]{};
  gpu_swiglu_ref(g, u, sy, 2u);
  if (std::fabs(rq[0]) < 1e-3f && std::fabs(rq[1] - 1.f) < 1e-3f && std::fabs(sy[0]) < 1e-4f) ++pass;

  DescSetRing8 dr; for (int i=0;i<8;++i) dr.next();
  StagingPool sp{256, 0, 0}; u32 o1=0, o2=0;
  if (dr.gen == 1u && sp.alloc(20, o1) && sp.alloc(20, o2) && o1 == 0u && o2 == 64u &&
      occupancy_pct(24, 32) == 75u && roofline_compute_bound(1000.f, 10.f, 50.f)) ++pass;

  GpuFenceTracker8 ft; ft.submit(10); ft.submit(20); ft.signal(15);
  VramBudgetGuard vg{256, 0};
  if (ft.is_done(10) && !ft.is_done(20) && ft.cnt == 1u &&
      vg.reserve(200) && !vg.reserve(100) && vg.avail_mb() == 56u &&
      gpu_thermal_duty(80.f) == 0.5f) ++pass;

  float page[4]{}; const float kv[2]={7.f, 9.f}; gpu_kv_append_ref(page, 1u, kv, 2u);
  const u8 pk[1]={0xA6u}; float dq[2]{}; gpu_dequant_q4_ref(pk, dq, 1u, 0.5f);
  if (page[2] == 7.f && page[3] == 9.f && std::fabs(dq[0] + 1.f) < 1e-4f && std::fabs(dq[1] - 1.f) < 1e-4f) ++pass;

  CmdBatcher16 cb; for (int i=0;i<12;++i) cb.record(i % 2 == 0);
  GpuTelemetry tm; tm.add(10.f); tm.add(30.f);
  const u8 msg[4]={'T','R','V','K'};
  if (cb.need_flush() && cb.barriers == 6u && std::fabs(tm.avg_us() - 20.f) < 1e-4f &&
      gpu_checksum_u32(msg, 4u) != 0u && sizeof(VkMagicHeader) == 16u) ++pass;

  if (domain09_full_lock()) ++pass;

  std::printf("Phase 027 (D09-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
