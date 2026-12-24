#pragma once
#include <cstdint>
#include "d13_mag_a2.hpp"
namespace tr::d13 {
struct MagRule { std::uint16_t key_id=0; std::uint8_t specificity=0, is_apavada=0; std::uint32_t val_hash=0; };
inline bool titans_mag_write_gate(std::uint16_t surprise_pm, std::uint16_t min_pm, bool verified) {
  return verified && surprise_pm >= min_pm;
}
inline std::uint32_t mag_apavada_resolve(const MagRule& gen, const MagRule& spec) {
  if (spec.is_apavada && !gen.is_apavada) return spec.val_hash;
  return (spec.specificity >= gen.specificity) ? spec.val_hash : gen.val_hash;
}
} // namespace tr::d13
