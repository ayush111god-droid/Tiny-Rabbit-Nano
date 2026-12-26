#!/usr/bin/env python3
"""GLUTTONY — Phase 8: Cross-Architecture Intelligence Fusion (Tool-Verified Multi-Expert Consensus)"""
import json, re, subprocess, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "gluttony"))
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra, dvarapala, healer, moe_gate, refinery

RUNTIME_CFG = ROOT / "agent" / "runtime_config.json"

def try_sympy(query: str):
    m = re.match(r"^(solve|diff|integrate|simplify)\s*:\s*(.+)$", query.strip(), re.I)
    if not m: return None
    op, expr_str = m.group(1).lower(), m.group(2).strip().replace("^", "**")
    try:
        import sympy as sp
        x = sp.Symbol("x")
        if op == "solve":
            sol = sp.solve(sp.sympify(expr_str.split("=")[0]) - sp.sympify(expr_str.split("=")[1]), x) if "=" in expr_str else sp.solve(sp.sympify(expr_str), x)
            return {"verifier": "sympy", "op": op, "answer": [str(s) for s in sol], "confidence": 1.0}
        e = sp.sympify(expr_str)
        res = sp.diff(e, x) if op == "diff" else (sp.integrate(e, x) if op == "integrate" else sp.simplify(e))
        return {"verifier": "sympy", "op": op, "answer": str(res), "confidence": 1.0}
    except Exception as e:
        return {"verifier": "sympy", "op": op, "error": str(e), "confidence": 0.0}

def _jaccard_tokens(a: str, b: str) -> float:
    sa, sb = set(re.findall(r"[a-z0-9]{2,}", a.lower())), set(re.findall(r"[a-z0-9]{2,}", b.lower()))
    return round(len(sa & sb) / len(sa | sb), 4) if (sa and sb) else 0.0

def _run_gguf(model_path: str, llama_bin: str, prompt: str, threads: int) -> str:
    cmd = ["nice","-n","19",llama_bin,"-m",model_path,"-t",str(threads),"-c","512","-n","96","--temp","0.15","--single-turn","--simple-io","-p",prompt]
    try: return subprocess.run(cmd, capture_output=True, text=True, timeout=45).stdout.strip()[-500:]
    except Exception: return ""

def fuse(query: str, allow_llm: bool = True) -> dict:
    t0 = time.perf_counter()
    sym = try_sympy(query)
    if sym and sym.get("confidence", 0.0) == 1.0:
        return {"mode": "EXACT_VERIFIED", "ms": round((time.perf_counter()-t0)*1000, 2), **sym}
    kb = refinery.query(query, limit=2)
    ctx_snips = [h["snippet"] for h in kb.get("hits", [])]
    vitals = healer.sense_vitals(); threads = vitals["recommended_threads"]
    routing = moe_gate.route(query, top_k=1 if vitals["pitta_overload"] else 2)
    answers = []
    if allow_llm and RUNTIME_CFG.exists():
        cfg = json.loads(RUNTIME_CFG.read_text(encoding="utf-8"))
        models, llama_bin = cfg.get("models", {}), cfg.get("llama_cli", str(Path.home() / "llama.cpp/build/bin/llama-cli"))
        if Path(llama_bin).exists():
            ctx = ("Context: " + " | ".join(ctx_snips)[:300] + "\n") if ctx_snips else ""
            for pick in routing["selected"]:
                mp = models.get(pick["expert"])
                if mp and Path(mp).exists():
                    out = _run_gguf(mp, llama_bin, f"{ctx}Answer concisely and accurately: {query}", threads)
                    if out: answers.append({"expert": pick["expert"], "weight": pick["weight"], "text": out})
    if len(answers) >= 2:
        agree = _jaccard_tokens(answers[0]["text"], answers[1]["text"])
        conf = round(min(0.95, 0.45 + 0.5 * agree + (0.1 if ctx_snips else 0.0)), 3)
        return {"mode": "MULTI_EXPERT_FUSION", "confidence": conf, "agreement": agree, "threads": threads,
                "experts": [a["expert"] for a in answers], "answer": answers[0]["text"],
                "needs_online_shift": conf < 0.60, "ms": round((time.perf_counter()-t0)*1000, 2)}
    if len(answers) == 1:
        conf = round(0.55 + (0.15 if ctx_snips else 0.0), 3)
        return {"mode": "SINGLE_EXPERT_THERMAL_SAFE", "confidence": conf, "threads": threads,
                "experts": [answers[0]["expert"]], "answer": answers[0]["text"],
                "needs_online_shift": conf < 0.60, "ms": round((time.perf_counter()-t0)*1000, 2)}
    conf = 0.70 if ctx_snips else 0.15
    return {"mode": "KB_GROUNDED" if ctx_snips else "OFFLINE_GAP", "confidence": conf, "threads": threads,
            "planned_experts": [p["expert"] for p in routing["selected"]], "kb_hits": ctx_snips,
            "needs_online_shift": conf < 0.60, "ms": round((time.perf_counter()-t0)*1000, 2)}

def selftest() -> dict:
    r1 = fuse("solve: x^2 - 5*x + 6 = 0", allow_llm=False)
    r2 = fuse("diff: x^3 + 2*x", allow_llm=False)
    r3 = fuse("quarantine vitals healer", allow_llm=False)
    r4 = fuse("zxqv998811 nonexistent_offline_gap_probe", allow_llm=False)
    ok = (r1.get("answer")==["2","3"] and r1.get("confidence")==1.0 and r2.get("answer")=="3*x**2 + 2"
          and r3.get("mode")=="KB_GROUNDED" and r4.get("needs_online_shift") is True)
    return {"selftest_passed": ok, "sympy_solve": r1.get("answer"), "sympy_diff": r2.get("answer"),
            "kb_mode": r3.get("mode"), "gap_triggers_online": r4.get("needs_online_shift"), "threads": r3.get("threads")}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "ask": print(json.dumps(fuse(" ".join(sys.argv[2:])), indent=2))
    else: print("Commands: selftest | ask <query>")

if __name__ == "__main__": main()
