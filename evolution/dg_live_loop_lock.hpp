#pragma once
#include <cstdint>
#include "dg_sandbox_evaluator.hpp"
namespace tr::evo {
// Phase 099 (DG-03): Live Darwin-Godel Loop & "TRDG" Lock
enum class LoopOutcome : u8 { PROMOTED=0, HALTED_GPIO4=1, REJECTED_SANDBOX=2, AWAITING_OWNER=3, REJECTED_ARCHIVE=4 };
inline u32 dg_chain_hash(u32 prev, u32 pid, u32 ph, u8 out) {
  u32 h = ((prev ? prev : 2166136261u) ^ pid) * 16777619u;
  h = (h ^ ph) * 16777619u; h = (h ^ u32(out)) * 16777619u;
  return h ? h : 1u;
}
struct DarwinGodelLoop {
  DarwinGodelArchive16 archive{}; u32 audit_tip=2166136261u; u16 cycles=0u, promoted_count=0u;
  void init(const CoreSeal& s) { archive.init(s); audit_tip=2166136261u; cycles=0u; promoted_count=0u; }
  LoopOutcome log(u32 pid, u32 ph, LoopOutcome o) { audit_tip = dg_chain_hash(audit_tip, pid, ph, u8(o)); return o; }
  LoopOutcome step(const MutationProposal& p, const SandboxResult& r, const CoreSeal& core,
                   u16 min_gain, bool owner_ok, bool gpio4_stop, u32* out_id = nullptr) {
    ++cycles;
    if (gpio4_stop) return log(0u, p.patch_hash, LoopOutcome::HALTED_GPIO4);
    if (evaluate_sandbox(p, r, min_gain) != SandboxVerdict::ACCEPT) return log(0u, p.patch_hash, LoopOutcome::REJECTED_SANDBOX);
    if (!owner_ok) return log(0u, p.patch_hash, LoopOutcome::AWAITING_OWNER);
    u32 eid = archive.alloc_e_part();
    GenomeEntry g{eid, p.parent_id, p.domain_id, p.niche_bin, r.cand_fitness_pm, r.pramana_pm, p.patch_hash, 1u};
    if (!archive.admit(g, core)) return log(eid, p.patch_hash, LoopOutcome::REJECTED_ARCHIVE);
    ++promoted_count;
    if (out_id) *out_id = eid;
    return log(eid, p.patch_hash, LoopOutcome::PROMOTED);
  }
};
struct DgLockCert { u32 magic=0; u16 base_parts=0, promoted=0; u32 audit_tip=0, crc=0; };
inline DgLockCert make_dg_lock_cert(const DarwinGodelLoop& l) {
  DgLockCert c{0x47445254u, 1800u, l.promoted_count, l.audit_tip, 0u};
  c.crc = c.magic ^ (u32(c.base_parts) << 16) ^ u32(c.promoted) ^ c.audit_tip; return c;
}
inline bool dg_lock_cert_valid(const DgLockCert& c) {
  u32 e = c.magic ^ (u32(c.base_parts) << 16) ^ u32(c.promoted) ^ c.audit_tip;
  return c.magic == 0x47445254u && c.base_parts == 1800u && c.audit_tip != 0u && c.crc == e;
}
inline bool dg_p099_self_check() {
  CoreSeal s{1u, 2u, 3u, 4u}; DarwinGodelLoop l; l.init(s);
  MutationProposal p{0u, 20u, 1u, 0u, 0xFACEu, 8192u, 4096u};
  SandboxResult r{1u, 12u, 12u, 850u, 895u, 850u, 930u, 0x1111u, 0x1111u, 8192u};
  u32 eid = 0u;
  return l.step(p, r, s, 20u, true, false, &eid) == LoopOutcome::PROMOTED &&
         eid == 1801u && dg_lock_cert_valid(make_dg_lock_cert(l));
}
inline bool dg_full_engine_lock() { return dg_p097_self_check() && dg_p098_self_check() && dg_p099_self_check(); }
} // namespace tr::evo
