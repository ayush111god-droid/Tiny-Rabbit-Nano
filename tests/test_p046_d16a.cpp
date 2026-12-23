#include <cstdio>
#include <cmath>
#include "d16_proc_a2.hpp"
using namespace tr::d16;

int main() {
  int pass = 0;
  u32 th1 = proc_trigger_hash("Flash_Firmware"), th2 = proc_trigger_hash("flash_firmware");
  if (th1 == th2 && th1 != proc_trigger_hash("other")) ++pass;

  ProcRegistry16 reg;
  reg.upsert(ProcSkill{10u, th1, 5u, 5u, 4u, 1u, 1u, 0u});
  reg.record_outcome(10u, true);
  if (reg.find_by_trigger(th1) == 0 && reg.slots[0].runs == 6u && reg.slots[0].wins == 6u) ++pass;

  ProcSkill bad{11u, 99u, 5u, 1u, 2u, 1u, 1u, 0u};
  if (proc_should_promote_habit(reg.slots[0]) && proc_should_demote(bad)) ++pass;

  const PaniniSutraRule rules[2] = {{0b01u, 100u, 10u, 0u}, {0b11u, 200u, 1u, 1u}};
  if (panini_select_rule(0b11u, rules, 2u) == 200u &&
      panini_select_rule(0b01u, rules, 2u) == 100u) ++pass;

  if (std::fabs(proc_step_latency_ewma(100.f, 200.f, 0.25f) - 125.f) < 1e-3f &&
      proc_skill_utility(0.9f, 50.f, 200.f) > proc_skill_utility(0.9f, 180.f, 200.f)) ++pass;

  Playbook8 pb;
  pb.push({1u, 0u, 0b001u, 0b010u});
  pb.push({2u, 0u, 0b011u, 0b100u});
  if (playbook_validate_chain(pb, 0b001u) && !playbook_validate_chain(pb, 0b000u)) ++pass;

  if (proc_anuvritti_inherit(0b1011u, 0b0100u, 0b0010u) == 0b1101u &&
      skill_upgrade_approved(0.80f, 0.85f, 4u) && !skill_upgrade_approved(0.80f, 0.81f, 4u)) ++pass;

  HabitCache8 hc; hc.put(th1, 42u);
  if (hc.lookup(th1) == 42u && hc.lookup(12345u) == 0u && proc_rollback_needed(2u)) ++pass;

  if (std::fabs(proc_compression_ratio(12u, 3u) - 4.f) < 1e-4f &&
      proc_safety_precheck(0b011u, 0b111u, true) && !proc_safety_precheck(0b011u, 0b111u, false)) ++pass;

  if (proc_a_self_check()) ++pass;

  std::printf("Phase 046 (D16-A) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
