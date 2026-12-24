#pragma once
#include <cstdint>
namespace tr::d21 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D21P21-P22: 8-slot shared multi-agent blackboard & 8-slot FIFO inter-agent mailbox
struct BlackboardEntry { u16 key_id=0, writer=0; u32 val_hash=0, epoch=0; u8 valid=0; };
struct AgentBlackboard8 {
  BlackboardEntry e[8]{};
  bool write(u16 key, u16 writer, u32 vh, u32 ep) {
    for (int i=0; i<8; ++i) if (e[i].valid && e[i].key_id == key) { e[i]={key,writer,vh,ep,1u}; return true; }
    for (int i=0; i<8; ++i) if (!e[i].valid) { e[i]={key,writer,vh,ep,1u}; return true; }
    return false;
  }
  u32 read(u16 key) const {
    for (int i=0; i<8; ++i) if (e[i].valid && e[i].key_id == key) return e[i].val_hash;
    return 0u;
  }
};
struct AgentMsg { u16 from_id=0, to_id=0; u8 kind=0; u32 payload_hash=0; };
struct AgentMailbox8 {
  AgentMsg q[8]{}; u8 head=0, tail=0, count=0;
  bool push(const AgentMsg& m) {
    if (count >= 8u) return false;
    q[tail] = m; tail = u8((tail + 1u) & 7u); ++count; return true;
  }
  bool pop(AgentMsg& out) {
    if (!count) return false;
    out = q[head]; head = u8((head + 1u) & 7u); --count; return true;
  }
};
// D21P23-P26: EDF deadline scheduler, contingency branch, quorum vote & resource fit
inline int plan_deadline_edf_idx(const u32* dl, const u8* act, u8 n) {
  int best = -1; u32 bd = 0xFFFFFFFFu;
  for (u8 i=0; i<n; ++i) if (act[i] && (best < 0 || dl[i] < bd)) { bd = dl[i]; best = int(i); }
  return best;
}
inline u16 plan_contingency_branch(bool primary_ok, u16 p_next, u16 fb_next) {
  return primary_ok ? p_next : fb_next;
}
inline u8 agent_quorum_vote(const u8* votes, u8 n) {
  u8 c1=0u, c2=0u;
  for (u8 i=0; i<n; ++i) { if (votes[i] == 1u) ++c1; else if (votes[i] == 2u) ++c2; }
  if (c1 > c2) return 1u;
  if (c2 > c1) return 2u;
  return 0u;
}
inline bool plan_resource_fit(u32 req_ram, u32 avail_ram, u8 req_c, u8 avail_c) {
  return req_ram <= avail_ram && req_c <= avail_c;
}
// D21P27-P30: Stagnation guard, rollback step, Panini Kriya goal match & load balancer
inline bool agent_stagnation_detected(u8 no_prog, u8 limit=3u) { return no_prog >= limit; }
inline u8 plan_rollback_to_step(u8 cur_step, u8 last_good) { return last_good <= cur_step ? last_good : cur_step; }
inline bool panini_kriya_goal_match(u32 state_mask, u32 goal_mask) { return (state_mask & goal_mask) == goal_mask; }
inline int agent_load_balance_idx(const u16* loads, u8 n) {
  int best = -1; u16 low = 0xFFFFu;
  for (u8 i=0; i<n; ++i) if (best < 0 || loads[i] < low) { low = loads[i]; best = int(i); }
  return best;
}
} // namespace tr::d21
