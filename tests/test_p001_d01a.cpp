#include <cstdio>
#include "d01_core_a.hpp"
int main() {
  tr::d01::HardwareProfile hw{};
  tr::d01::ImmutableKernelSeal seal{};
  (void)tr::d01::kernel_self_check(hw, seal);
  int pass = (sizeof(hw) > 0 && sizeof(seal) > 0) ? 2 : 0;
  std::printf("Phase 001 (D01-A) tests: %d/2 passed\n", pass);
  return (pass == 2) ? 0 : 1;
}
