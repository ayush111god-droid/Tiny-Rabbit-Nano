#!/usr/bin/env python3
"""Unified GLUTTONY Tool Hub — Fast offline dispatcher for Tiny Rabbit Nano."""
import importlib.util, json, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ORGAN_MAP = ROOT / "gluttony" / "organs" / "organ_map.json"

def load_map() -> dict:
    return json.loads(ORGAN_MAP.read_text(encoding="utf-8")) if ORGAN_MAP.exists() else {}

def _load_fn(name: str, entry: dict):
    spec = importlib.util.spec_from_file_location(f"tr_tool_{name}", ROOT / entry["file"])
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return getattr(mod, name)

def call_tool(name: str, args=None, kwargs=None):
    omap = load_map()
    if name not in omap:
        raise KeyError(f"Unknown tool: {name}")
    fn = _load_fn(name, omap[name])
    t0 = time.perf_counter()
    res = fn(*(args or []), **(kwargs or {}))
    return {"tool": name, "result": res, "ms": round((time.perf_counter() - t0) * 1000.0, 4)}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "stats"
    omap = load_map()
    if cmd == "stats":
        cats = {}
        for v in omap.values():
            c = v.get("category", "assimilated")
            cats[c] = cats.get(c, 0) + 1
        print(json.dumps({"total_tools": len(omap), "categories": cats}, indent=2))
    elif cmd == "list":
        cf = sys.argv[2] if len(sys.argv) > 2 else ""
        print("\n".join(sorted(k for k, v in omap.items() if not cf or v.get("category") == cf)))
    elif cmd == "search":
        q = (sys.argv[2] if len(sys.argv) > 2 else "").lower()
        hits = [k for k in sorted(omap) if q in k.lower() or q in omap[k].get("category", "").lower()]
        print(json.dumps({"query": q, "count": len(hits), "matches": hits}, indent=2))
    elif cmd == "run":
        if len(sys.argv) < 3:
            print("Usage: tool_hub.py run <name> '[args]'"); sys.exit(1)
        args = json.loads(sys.argv[3]) if len(sys.argv) > 3 else []
        print(json.dumps(call_tool(sys.argv[2], args=args if isinstance(args, list) else [args]), indent=2))
    else:
        print("Commands: stats | list [category] | search <q> | run <name> '[args]'")

if __name__ == "__main__":
    main()
