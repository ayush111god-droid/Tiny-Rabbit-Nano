#include <cstdio>
#include "c12_gluttony_lock.hpp"
using namespace tr::refinery;
int main() {
  int pass = 0;
  if (chanakya_escalate(0u, false, false) == UpayaTier::SAMA &&
      chanakya_escalate(2u, false, false) == UpayaTier::BHEDA) ++pass;
  if (chanakya_escalate(0u, true, false) == UpayaTier::DANDA &&
      chanakya_escalate(0u, false, true) == UpayaTier::DANDA) ++pass;
  if (gluttony_sd_cap_ok(GLUTTONY_SD_CAP_BYTES) && !gluttony_sd_cap_ok(GLUTTONY_SD_CAP_BYTES + 1ULL)) ++pass;
  if (termux_thermal_ok(42000) && !termux_thermal_ok(46000)) ++pass;
  if (spi_chip_interlock_ok(false, false) && spi_chip_interlock_ok(true, true) &&
      !spi_chip_interlock_ok(false, true)) ++pass;
  if (vajra_refinery_gate(1u, false, false, false, 1024ULL, 36000) &&
      !vajra_refinery_gate(1u, true, false, false, 1024ULL, 36000)) ++pass;
  GluttonyBatch ok{3u, 900u, 500u, 450u, 2097152ULL, 1000000ULL};
  if (gluttony_batch_admit(ok, 39000)) ++pass;
  GluttonyBatch low_p{3u, 800u, 500u, 400u, 2097152ULL, 0ULL};
  if (!gluttony_batch_admit(low_p, 39000) && !gluttony_batch_admit(ok, 48000)) ++pass;
  auto cert = make_refinery_master_cert(12u, 1800u, 1800u);
  if (refinery_master_cert_valid(cert)) ++pass;
  cert.parts_verified = 1799u;
  if (!refinery_master_cert_valid(cert)) ++pass;
  if (chamber11_self_check() && chamber12_self_check()) ++pass;
  if (refinery_all_12_chambers_lock()) ++pass;
  std::printf("Phase 096 (Refinery C11-C12 MASTER LOCK) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
