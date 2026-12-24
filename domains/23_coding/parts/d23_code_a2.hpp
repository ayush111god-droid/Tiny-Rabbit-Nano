#pragma once
#include <cstdint>
#include "d23_code_a1.hpp"
namespace tr::d23 {
// D23P11-P13: Patch hunk & 8-hunk patch set with overlap & churn checks
struct PatchHunk { u16 file_id=0; u32 start_line=0, del_lines=0, add_lines=0, pre_hash=0, post_hash=0; };
struct PatchSet8 {
  PatchHunk h[8]{}; u8 count=0;
  bool add(const PatchHunk& x) { if (count >= 8u) return false; h[count++] = x; return true; }
  u32 total_churn() const {
    u32 c=0; for (u8 i=0; i<count; ++i) c += h[i].del_lines + h[i].add_lines;
    return c;
  }
  bool has_overlapping_hunks() const {
    for (u8 i=0; i<count; ++i)
      for (u8 j=u8(i+1u); j<count; ++j)
        if (h[i].file_id == h[j].file_id &&
            code_span_overlap(h[i].start_line, h[i].start_line + (h[i].del_lines ? h[i].del_lines : 1u),
                              h[j].start_line, h[j].start_line + (h[j].del_lines ? h[j].del_lines : 1u)))
          return true;
    return false;
  }
};
// D23P14-P18: Clean apply, Panini Anuvritti scope, dead code ratio, lint & include DAG
inline bool patch_applies_cleanly(u32 live_h, u32 pre_h) { return live_h != 0u && live_h == pre_h; }
inline u32 panini_anuvritti_scope_inherit(u32 outer_syms, u32 inner_defs, u32 shadowed) {
  return (outer_syms & ~shadowed) | inner_defs;
}
inline u16 dead_code_ratio_pm(u32 dead, u32 total) {
  return total ? u16((u64(dead) * 1000ull) / u64(total)) : 0u;
}
inline bool static_lint_clean(u16 errs, u16 warns, bool werror) {
  return errs == 0u && (!werror || warns == 0u);
}
inline bool include_cycle_free(u8 n, const u8 adj[8]) {
  u8 indeg[8]{};
  for (u8 u=0; u<n; ++u)
    for (u8 v=0; v<n; ++v) if (adj[u] & (1u << v)) ++indeg[v];
  u8 visited=0; bool prog=true;
  u8 done=0;
  while (prog) {
    prog = false;
    for (u8 u=0; u<n; ++u) {
      if (!(done & (1u << u)) && indeg[u] == 0u) {
        done |= u8(1u << u); ++visited; prog = true;
        for (u8 v=0; v<n; ++v) if (adj[u] & (1u << v)) --indeg[v];
      }
    }
  }
  return visited == n;
}
// D23P19-P20: D23-A self-check
inline bool code_a_self_check() {
  const u8 dag[8] = {0b010u, 0b100u, 0u, 0u, 0u, 0u, 0u, 0u};
  return include_cycle_free(3u, dag) && static_lint_clean(0u, 0u, true) &&
         panini_sutra_parse_ok(4u, 4u, 0);
}
} // namespace tr::d23
