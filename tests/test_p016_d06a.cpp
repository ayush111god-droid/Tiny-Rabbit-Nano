#include <cstdio>
#include <cmath>
#include "domains/06_kv_cache/parts/d06_kv_a2.hpp"
using namespace tr::d06;

int main() {
  int pass = 0;
  KvConfig cfg{12, 4, 64, 16, 1};
  if (kv_bytes_per_token(cfg) == 6144u && kv_bytes_per_block(cfg) == 98304u &&
      kv_max_tokens_for_ram(3670016u, cfg) == 597u) ++pass;

  KvBlockPool32 pool;
  int b0 = pool.alloc(), b1 = pool.alloc();
  if (b0 == 0 && b1 == 1 && pool.free_count() == 30u && std::fabs(kv_memory_pressure(pool) - 2.f/32.f) < 1e-4f) ++pass;

  KvPageTable pt; pt.phys[0] = u16(b0); pt.phys[1] = u16(b1); pt.n_blks = 2; pt.seq_len = 24;
  auto a = pt.resolve(19u);
  pt.truncate(10u, pool);
  if (a.phys_blk == 1u && a.slot == 3u && pt.n_blks == 1u && pool.free_count() == 31u) ++pass;

  pool.inc_ref(u32(b0));
  int c0 = kv_cow_clone_block(pool, u16(b0));
  if (c0 >= 0 && c0 != b0 && !pool.cow_needed(u32(b0))) ++pass;

  if (map_sink_slot(0u, 4u, 16u) == 0u && map_sink_slot(3u, 4u, 16u) == 3u &&
      map_sink_slot(16u, 4u, 16u) == 4u) ++pass;

  const u32 p1[3] = {10, 20, 30};
  KvPrefixCache8 pc; u64 h = kv_prefix_hash64(p1, 3u); pc.put(h, 7u);
  if (pc.find(h) == 7 && pc.find(h + 1u) == -1) ++pass;

  KvRing16 ring; float k[8]{1,0,0,0,0,0,0,0}, v[8]{2,0,0,0,0,0,0,0};
  for (u32 i=0; i<20u; ++i) ring.append(k, v, i);
  if (ring.s[0].pos == 0u && ring.s[1].pos == 1u && ring.count == 16u) ++pass;

  OnlineSoftmax os; os.update(1.0f); os.update(1.0f);
  if (std::fabs(kv_dot_qk(k, k, 4u) - 0.5f) < 1e-4f && std::fabs(os.l - 2.0f) < 1e-4f) ++pass;

  for (u32 i=2; i<16u; ++i) kv_add_importance(ring, i, float(i));
  kv_add_importance(ring, 5u, -5.f);
  if (kv_select_evict_h2o(ring, 2u) == 5u && kv_gqa_head_map(7u, 16u, 4u) == 1u &&
      kv_sliding_mask(20u, 1u, 2u, 8u) && !kv_sliding_mask(20u, 5u, 2u, 8u) &&
      !kv_sliding_mask(10u, 11u, 2u, 8u)) ++pass;

  if (kv_a_self_check()) ++pass;

  std::printf("Phase 016 (D06-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
