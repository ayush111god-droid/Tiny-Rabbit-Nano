#!/usr/bin/env python3
"""Tiny Rabbit Nano — Unified AI Brain (v3.3: Real Binaries + Real Libs + GLUTTONY + Vault + GGUF)"""
import ast, json, operator, re, shlex, struct, subprocess, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "gluttony"))
import tool_hub, real_tools

VAULT_BIN = ROOT / "vault" / "smriti" / "sutra_atoms.trbin"
RUNTIME_CFG = ROOT / "agent" / "runtime_config.json"
_OPS = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul, ast.Div: operator.truediv,
        ast.FloorDiv: operator.floordiv, ast.Mod: operator.mod, ast.USub: operator.neg, ast.UAdd: operator.pos}

def safe_math(expr: str):
    if not re.fullmatch(r"[0-9\s\.\+\-\*\/\%\(\)\^]+", expr.strip()): return None
    try: tree = ast.parse(expr.strip().replace("^", "**"), mode="eval")
    except SyntaxError: return None
    def _ev(n):
        if isinstance(n, ast.Expression): return _ev(n.body)
        if isinstance(n, ast.Constant) and isinstance(n.value, (int, float)): return n.value
        if isinstance(n, ast.UnaryOp) and type(n.op) in _OPS: return _OPS[type(n.op)](_ev(n.operand))
        if isinstance(n, ast.BinOp):
            if isinstance(n.op, ast.Pow):
                b, e = _ev(n.left), _ev(n.right)
                if abs(e) > 100 or abs(b) > 1e6: raise ValueError("exponent limit")
                return b ** e
            if type(n.op) in _OPS: return _OPS[type(n.op)](_ev(n.left), _ev(n.right))
        raise ValueError("unsupported")
    try:
        v = _ev(tree)
        return round(v, 6) if isinstance(v, float) else v
    except Exception: return None

def try_command(query: str):
    q, omap = query.strip(), tool_hub.load_map()
    if q == "/status":
        reg = real_tools.scan()
        return {"layer": "STATUS", "real_binaries": reg["installed_binaries_count"],
                "real_py_pkgs": reg["installed_py_pkgs_count"], "gluttony_tools": len(omap),
                "grand_total_tools": reg["total_real_heavy_tools"] + len(omap)}
    if q == "/real":
        reg = real_tools.scan()
        return {"layer": "L1_REAL", "binaries": sorted(reg["binaries"]), "py_pkgs": sorted(reg["python_pkgs"]),
                "total": reg["total_real_heavy_tools"]}
    if q.startswith("/bin "):
        toks = shlex.split(q[5:].strip())
        if not toks: return {"layer": "L1_BIN_ERR", "error": "Usage: /bin <binary> [args...]"}
        return {"layer": "L1_BIN", **real_tools.run_bin(toks[0], toks[1:])}
    if q.startswith("/quote "):
        sym = q[7:].strip().upper()
        try:
            import yfinance as yf
            hist = yf.Ticker(sym).history(period="5d")
            if hist.empty: return {"layer": "L1_QUOTE", "symbol": sym, "error": "no data"}
            last = hist.iloc[-1]
            return {"layer": "L1_QUOTE", "symbol": sym, "close": round(float(last["Close"]), 4),
                    "high": round(float(last["High"]), 4), "low": round(float(last["Low"]), 4)}
        except Exception as e:
            return {"layer": "L1_QUOTE_ERR", "symbol": sym, "error": str(e)}
    if q.startswith("/tools"):
        term = q[6:].strip().lower()
        if not term:
            cats = {}
            for v in omap.values():
                c = v.get("category", "assimilated"); cats[c] = cats.get(c, 0) + 1
            return {"layer": "L1_HUB", "total_tools": len(omap), "categories": cats}
        hits = [k for k in sorted(omap) if term in k.lower() or term in omap[k].get("category", "").lower()]
        return {"layer": "L1_SEARCH", "query": term, "count": len(hits), "matches": hits[:30]}
    if q.startswith("/run "):
        parts = q[5:].strip().split(None, 1)
        try:
            args = json.loads(parts[1]) if len(parts) > 1 else []
            return {"layer": "L1_TOOL", **tool_hub.call_tool(parts[0], args=args if isinstance(args, list) else [args])}
        except Exception as e:
            return {"layer": "L1_TOOL_ERR", "tool": parts[0], "error": str(e)}
    m = re.fullmatch(r"([a-zA-Z_][a-zA-Z0-9_]*)\((.*)\)", q, re.DOTALL)
    if m and m.group(1) in omap:
        try:
            args = list(ast.literal_eval(f"({m.group(2).strip()},)")) if m.group(2).strip() else []
            return {"layer": "L1_TOOL", **tool_hub.call_tool(m.group(1), args=args)}
        except Exception as e:
            return {"layer": "L1_TOOL_ERR", "tool": m.group(1), "error": str(e)}
    return None

def search_vault(query: str, top_k: int = 3) -> list:
    if not VAULT_BIN.exists(): return []
    toks = {w.lower() for w in re.findall(r"[a-zA-Z0-9_]{3,}", query)}
    if not toks: return []
    data, hits, pos = VAULT_BIN.read_bytes(), [], 0
    while pos + 4 <= len(data):
        ln = struct.unpack("<I", data[pos:pos+4])[0]; pos += 4
        if ln == 0 or pos + ln > len(data): break
        chunk = data[pos:pos+ln].decode("utf-8", errors="ignore"); pos += ln
        sc = sum(1 for t in toks if t in chunk.lower())
        if sc > 0: hits.append((sc, chunk[:240]))
    hits.sort(key=lambda x: x[0], reverse=True)
    return [h[1] for h in hits[:top_k]]

def route_gguf(query: str) -> dict:
    if not RUNTIME_CFG.exists(): return {"layer": "L3_OFFLINE", "answer": "Run agent/auto_adapt.py first."}
    cfg = json.loads(RUNTIME_CFG.read_text(encoding="utf-8"))
    models, llama_bin, ql = cfg.get("models", {}), cfg.get("llama_cli", str(Path.home() / "llama.cpp/build/bin/llama-cli")), query.lower()
    if any(k in ql for k in ("code","python","c++","bug","regex","script","elf","hex")): pick = "ds-coder.gguf"
    elif any(k in ql for k in ("math","solve","integral","matrix","rsi","sharpe")): pick = "math.gguf"
    elif any(k in ql for k in ("physics","chemistry","bio","circuit","esp32","uart")): pick = "science.gguf"
    else: pick = "general.gguf"
    mpath = models.get(pick) or (next(iter(models.values())) if models else None)
    if not mpath or not Path(mpath).exists() or not Path(llama_bin).exists():
        return {"layer": "L3_OFFLINE", "answer": "Local GGUF model or llama-cli missing."}
    cmd = ["nice", "-n", "19", llama_bin, "-m", mpath, "-t", "2", "-c", "512", "-n", "96", "--temp", "0.2", "--single-turn", "--simple-io", "-p", f"Answer concisely: {query}"]
    t0 = time.perf_counter()
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
    return {"layer": "L3_GGUF", "model": Path(mpath).name, "ms": round((time.perf_counter()-t0)*1000, 1), "answer": p.stdout.strip()[-600:]}

def ask(query: str) -> dict:
    t = try_command(query)
    if t is not None: return t
    mv = safe_math(query)
    if mv is not None: return {"layer": "L1_MATH", "result": mv}
    vh = search_vault(query)
    if vh: return {"layer": "L2_VAULT", "hits": vh}
    try:
        import harvester
        if hasattr(harvester, "log_curiosity"): harvester.log_curiosity(query)
    except Exception: pass
    return route_gguf(query)

def main():
    if len(sys.argv) > 1:
        print(json.dumps(ask(" ".join(sys.argv[1:])), indent=2)); return
    st = try_command("/status")
    print(f"Tiny Rabbit Nano v3.3 | {st['grand_total_tools']} tools ({st['real_binaries']} bins + {st['real_py_pkgs']} libs + {st['gluttony_tools']} organs)")
    print("Commands: /status | /real | /bin <cmd> [args] | /quote <SYM> | /tools [q] | /run <fn> '[args]' | fn(args)")
    while True:
        try: q = input("TR> ").strip()
        except (EOFError, KeyboardInterrupt): break
        if not q or q.lower() in ("exit", "quit"): break
        print(json.dumps(ask(q), indent=2))

if __name__ == "__main__":
    main()
