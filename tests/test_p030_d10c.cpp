#include <cstdio>
#include "d10_edge_c2.hpp"
using namespace tr::d10;
int main() {
  int pass = 0;
  if (termux_safe_threads(8u, 37000) == 8u) ++pass;
  if (termux_safe_threads(8u, 42000) == 4u) ++pass;
  if (termux_safe_threads(8u, 46000) == 1u) ++pass;
  if (edge_sd_quota_ok(1000u, 500u, 1500u) && !edge_sd_quota_ok(1000u, 501u, 1500u)) ++pass;
  if (edge_battery_ok(25u, false) && !edge_battery_ok(10u, false) && edge_battery_ok(10u, true)) ++pass;
  auto h = make_edge_lock_hdr(60u);
  if (edge_lock_hdr_valid(h)) ++pass;
  h.parts = 59u; if (!edge_lock_hdr_valid(h)) ++pass;
  if (domain10_full_lock()) ++pass;
  std::printf("Phase 030 (D10-C) tests: %d/8 passed\n", pass);
  return (pass == 8) ? 0 : 1;
}
