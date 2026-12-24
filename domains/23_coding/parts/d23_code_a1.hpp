#pragma once
#include <cstdint>
namespace tr::d23 {
using u8 = std::uint8_t; using u16 = std::uint16_t;
using u32 = std::uint32_t; using u64 = std::uint64_t; using i32 = std::int32_t;

// D23P01-P02: Symbol definition & 16-slot static symbol table
struct SymbolDef { u16 sym_id=0, file_id=0, line=0; u8 kind=0, vis=1; u32 sig_hash=0; };
struct SymbolTable16 {
  SymbolDef items[16]{}; u8 count=0;
  bool add(const SymbolDef& s) { if (count >= 16u || s.sym_id == 0u) return false; items[count++] = s; return true; }
  const SymbolDef* find(u16 id) const {
    for (u8 i=0; i<count; ++i) if (items[i].sym_id == id) return &items[i];
    return nullptr;
  }
  u8 count_in_file(u16 fid) const {
    u8 n=0; for (u8 i=0; i<count; ++i) if (items[i].file_id == fid) ++n;
    return n;
  }
};
// D23P03-P06: AST depth, Panini grammar balance, McCabe complexity & span overlap
struct AstNode { u16 id=0, parent=0; u8 kind=0, depth=0; u16 tok_span=0; };
inline u8 ast_max_depth(const AstNode* nodes, u8 n) {
  u8 mx=0; for (u8 i=0; i<n; ++i) if (nodes[i].depth > mx) mx = nodes[i].depth;
  return mx;
}
inline bool panini_sutra_parse_ok(u32 opens, u32 closes, i32 min_bal) {
  return opens == closes && min_bal >= 0;
}
inline u16 cyclomatic_complexity(u16 edges, u16 nodes, u16 comps) {
  i32 v = i32(edges) - i32(nodes) + 2 * i32(comps);
  return v < 1 ? 1u : u16(v);
}
inline bool code_span_overlap(u32 a0, u32 a1, u32 b0, u32 b1) { return a0 < b1 && b0 < a1; }
// D23P07-P10: FNV-1a source hash & type compatibility check
inline u32 fnv1a_code_hash(const char* s, u32 len) {
  u32 h = 2166136261u;
  for (u32 i=0; i<len; ++i) { h ^= u8(s[i]); h *= 16777619u; }
  return h;
}
inline bool type_compat_check(u16 lhs, u16 rhs, bool allow_widen) {
  if (lhs == rhs) return true;
  return allow_widen && lhs > rhs && (lhs / 10u) == (rhs / 10u);
}
} // namespace tr::d23
