#include <cstdio>
#include "d28_safe_a2.hpp"
using namespace tr::d28;

int main() {
  int pass = 0;
  VajraState ok{}, stopped{1u, 0u, 0u, 0u, 0u};
  if (!vajra_halted(ok) && vajra_halted(stopped)) ++pass;

  if (spi_voltage_interlock_ok(3300u, 3300u, true) &&
      !spi_voltage_interlock_ok(3300u, 1800u, true) &&
      !spi_voltage_interlock_ok(3300u, 3300u, false)) ++pass;

  if (watchdog_alive(1000u, 1400u, 500u) && !watchdog_alive(1000u, 1600u, 500u)) ++pass;

  if (prompt_injection_safe(true, false, false) && !prompt_injection_safe(true, true, false) &&
      !prompt_injection_safe(true, false, true)) ++pass;

  if (chanakya_escalation_level(0u, 0u) == 0u && chanakya_escalation_level(1u, 0u) == 1u &&
      chanakya_escalation_level(2u, 0u) == 2u && chanakya_escalation_level(3u, 0u) == 3u) ++pass;

  if (brownout_voltage_ok(3300u, 3000u) && !brownout_voltage_ok(2850u, 3000u) &&
      esp32_temp_safe(55, 80) && !esp32_temp_safe(85, 80)) ++pass;

  VajraPolicy8 pol;
  pol.add({1u, 3u, 1u, 0b0010u}); pol.add({2u, 1u, 0u, 0b0100u});
  if (pol.evaluate_blocked(0b0010u) && !pol.evaluate_blocked(0b0100u)) ++pass;

  if (fail_safe_mode_active(false, false, true) && !fail_safe_mode_active(false, false, false)) ++pass;

  if (redline_capability_allowed(false, false) && !redline_capability_allowed(true, false) &&
      redline_capability_allowed(true, true) && rate_burst_safe(10u, 20u)) ++pass;

  if (safe_a_self_check()) ++pass;

  std::printf("Phase 082 (D28-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
