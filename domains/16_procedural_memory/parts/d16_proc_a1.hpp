#pragma once
#include <cstdint>
namespace tr::d16 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D16P01-P03: Procedural skill record, Laplace success rate & normalized trigger hash
struct ProcSkill {
  u32 id=0, trigger_hash=0, runs=0, wins=0;
  u16 step_count=0, version=1;
  u8 active=0, pinned=0;
};
inline float proc_success_rate(const ProcSkill& s) {
  return float(s.wins + 1u) / float(s.runs + 2u);
}
inline u32 proc_trigger_hash(const char* s) {
  u32 h = 2166136261u;
  if (!s) return h;
  for (; *s; ++s) {
    u8 c = u8(*s);
    if (c >= 'A' && c <= 'Z') c = u8(c + 32u);
    h ^= c; h *= 16777619u;
  }
  return h;
}
// D16P04-P06: 16-slot procedural registry, habit promotion & failure demotion
struct ProcRegistry16 {
  ProcSkill slots[16]{}; u8 count=0;
  bool upsert(const ProcSkill& s) {
    for (u8 i=0; i<count; ++i) if (slots[i].id == s.id) { slots[i] = s; return true; }
    if (count >= 16u) return false;
    slots[count++] = s; return true;
  }
  int find_by_trigger(u32 th) const {
    for (u8 i=0; i<count; ++i) if (slots[i].active && slots[i].trigger_hash == th) return int(i);
    return -1;
  }
  bool record_outcome(u32 id, bool ok) {
    for (u8 i=0; i<count; ++i) if (slots[i].id == id) {
      ++slots[i].runs; if (ok) ++slots[i].wins; return true;
    }
    return false;
  }
};
inline bool proc_should_promote_habit(const ProcSkill& s) {
  return s.active && s.runs >= 5u && proc_success_rate(s) >= 0.85f;
}
inline bool proc_should_demote(const ProcSkill& s) {
  return s.active && !s.pinned && s.runs >= 4u && proc_success_rate(s) < 0.45f;
}
// D16P07-P10: Panini Apavada rule selector, latency EWMA & skill utility
struct PaniniSutraRule { u32 ctx_mask, action_id; u8 priority, is_apavada; };
inline u32 panini_select_rule(u32 ctx, const PaniniSutraRule* rules, u32 n) {
  u32 best_act = 0u; bool found = false; u8 best_apa = 0u, best_pri = 0u;
  for (u32 i=0; i<n; ++i) {
    if ((ctx & rules[i].ctx_mask) != rules[i].ctx_mask) continue;
    if (!found || rules[i].is_apavada > best_apa ||
        (rules[i].is_apavada == best_apa && rules[i].priority > best_pri)) {
      found = true; best_act = rules[i].action_id;
      best_apa = rules[i].is_apavada; best_pri = rules[i].priority;
    }
  }
  return best_act;
}
inline float proc_step_latency_ewma(float prev_ms, float obs_ms, float alpha=0.25f) {
  return prev_ms * (1.f - alpha) + obs_ms * alpha;
}
inline float proc_skill_utility(float sr, float lat_ms, float cap_ms) {
  float pen = (cap_ms > 1e-3f) ? (lat_ms / cap_ms) : 1.f;
  return sr - 0.25f * (pen > 1.f ? 1.f : pen);
}
} // namespace tr::d16
