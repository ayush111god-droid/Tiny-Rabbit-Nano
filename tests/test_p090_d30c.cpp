#include <cstdio>
#include "d30_gov_c2.hpp"
using namespace tr::d30;
int main() {
  int pass = 0;
  GovAuditRing8 r;
  if (r.record(10u, 1801u, 0u) && r.record(10u, 1801u, 1u) && r.verify_chain()) ++pass;
  r.e[0].ver_id = 9999u;
  if (!r.verify_chain()) ++pass;
  if (ghanapatha_rollback_equiv_ok(0x1234u, 0x1234u) && !ghanapatha_rollback_equiv_ok(0x1234u, 0x1235u)) ++pass;
  if (anvaya_vyatireka_gain_ok(0.91f, 0.84f, 0.05f) && !anvaya_vyatireka_gain_ok(0.86f, 0.85f, 0.05f)) ++pass;
  VajraConstitution ok{1u, 1u, 1u, 1u, 1u}, bad{1u, 0u, 1u, 1u, 1u};
  if (vajra_constitution_intact(ok) && !vajra_constitution_intact(bad)) ++pass;
  if (expansion_manifest_ready(30u, 1800u, 1801u) && !expansion_manifest_ready(29u, 1740u, 1801u)) ++pass;
  GovAuditRing8 r2; r2.record(1u, 1801u, 1u);
  auto gh = make_gov_lock_header(60u, r2.tip_hash);
  if (gov_lock_header_valid(gh, r2.tip_hash)) ++pass;
  gh.parts_locked = 59u;
  if (!gov_lock_header_valid(gh, r2.tip_hash)) ++pass;
  auto cert = make_layer1_1800_cert(30u, 1800u, ok);
  if (layer1_1800_complete_cert(cert)) ++pass;
  if (!layer1_1800_complete_cert(make_layer1_1800_cert(30u, 1800u, bad))) ++pass;
  if (domain30_full_lock()) ++pass;
  if (layer1_complete_lock()) ++pass;
  std::printf("Phase 090 (D30-C) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
