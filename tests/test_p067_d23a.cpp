#include <cstdio>
#include "d23_code_a2.hpp"
using namespace tr::d23;

int main() {
  int pass = 0;
  SymbolTable16 st;
  st.add({1u, 10u, 12u, 0u, 1u, 0x11u});
  st.add({2u, 10u, 40u, 1u, 1u, 0x22u});
  if (st.count == 2u && st.find(2u) != nullptr && st.count_in_file(10u) == 2u) ++pass;

  AstNode nodes[3] = {{1u, 0u, 0u, 1u, 10u}, {2u, 1u, 1u, 4u, 5u}, {3u, 1u, 2u, 2u, 3u}};
  if (ast_max_depth(nodes, 3u) == 4u && panini_sutra_parse_ok(6u, 6u, 0) &&
      !panini_sutra_parse_ok(6u, 6u, -1)) ++pass;

  if (cyclomatic_complexity(10u, 8u, 1u) == 4u &&
      code_span_overlap(10u, 20u, 15u, 25u) && !code_span_overlap(10u, 15u, 15u, 20u)) ++pass;

  u32 h1 = fnv1a_code_hash("int x=1;", 8u), h2 = fnv1a_code_hash("int x=2;", 8u);
  if (h1 != 0u && h1 != h2 && type_compat_check(14u, 12u, true) && !type_compat_check(24u, 12u, true)) ++pass;

  PatchSet8 ps;
  ps.add({1u, 10u, 3u, 5u, h1, h2});
  ps.add({1u, 20u, 2u, 4u, h1, h2});
  if (ps.total_churn() == 14u && !ps.has_overlapping_hunks()) ++pass;

  ps.add({1u, 12u, 2u, 1u, h1, h2});
  if (ps.has_overlapping_hunks() && patch_applies_cleanly(h1, h1) && !patch_applies_cleanly(h1, h2)) ++pass;

  if (panini_anuvritti_scope_inherit(0b0111u, 0b1000u, 0b0010u) == 0b1101u &&
      dead_code_ratio_pm(15u, 300u) == 50u) ++pass;

  if (static_lint_clean(0u, 2u, false) && !static_lint_clean(0u, 2u, true)) ++pass;

  const u8 dag[8] = {0b010u, 0b100u, 0u, 0u, 0u, 0u, 0u, 0u};
  const u8 cyc[8] = {0b010u, 0b100u, 0b001u, 0u, 0u, 0u, 0u, 0u};
  if (include_cycle_free(3u, dag) && !include_cycle_free(3u, cyc)) ++pass;

  if (code_a_self_check()) ++pass;

  std::printf("Phase 067 (D23-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
