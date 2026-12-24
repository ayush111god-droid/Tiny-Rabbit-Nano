#pragma once
#include <cstdint>
namespace tr::d30 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// D30P01-P03: Evolution proposal & 8-slot proposal queue (Layer-1 E1801+ growth)
struct EvolutionProposal {
  u32 prop_id=0; u16 target_part=0; u8 domain_id=0, risk_tier=0, touches_core=0, evidence_tier=0;
  u32 patch_hash=0;
};
inline bool proposal_valid(const EvolutionProposal& p) {
  return p.prop_id != 0u && p.domain_id >= 1u && p.domain_id <= 30u &&
         p.patch_hash != 0u && p.risk_tier <= 3u;
}
struct ProposalQueue8 {
  EvolutionProposal q[8]{}; u8 count=0;
  bool enqueue(const EvolutionProposal& p) {
    if (count >= 8u || !proposal_valid(p)) return false;
    q[count++] = p; return true;
  }
  u8 high_risk_count() const {
    u8 n=0; for (u8 i=0; i<count; ++i) if (q[i].risk_tier >= 2u) ++n;
    return n;
  }
};
// D30P04-P07: E1801+ dynamic expansion check, immutable core lock & Pramana evidence gate
inline bool expansion_part_id_valid(u32 part_num) { return part_num >= 1801u; }
inline bool touches_immutable_core(bool touches_vajra, bool touches_gpio4, bool touches_spi_lock) {
  return touches_vajra || touches_gpio4 || touches_spi_lock;
}
inline u8 proposal_risk_tier(bool schema_chg, bool runtime_chg, bool core_chg) {
  if (core_chg) return 3u;
  if (runtime_chg && schema_chg) return 2u;
  if (runtime_chg || schema_chg) return 1u;
  return 0u;
}
inline bool pramana_proposal_evidence_ok(u8 evidence_tier, u8 risk_tier) {
  return evidence_tier >= u8(risk_tier + 1u > 3u ? 3u : risk_tier + 1u);
}
// D30P08-P10: Proposal deduplication hash & rollback-plan requirement
inline u32 proposal_fingerprint(u16 target_part, u32 patch_hash) {
  u32 h = 2166136261u ^ u32(target_part); h *= 16777619u;
  h ^= patch_hash; h *= 16777619u;
  return h;
}
inline bool rollback_plan_required(u8 risk_tier) { return risk_tier >= 1u; }
} // namespace tr::d30
