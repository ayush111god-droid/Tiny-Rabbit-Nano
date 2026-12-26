#!/usr/bin/env python3
"""GLUTTONY — Phase 7: Training-Free Centroid MoE Gate + Layer Frankenmerge Planner + b1.58 Gate Shard"""
import hashlib, json, re, sys, time
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "gluttony"))
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra, weight_graft

DIM = 256
WEIGHTS_DIR = ROOT / "vault" / "weights"

EXPERT_SEEDS = {
    "ds-coder.gguf": "python c++ rust javascript code function class bug debug compiler elf binary hex assembly reverse engineering regex script git api sql",
    "math.gguf": "math algebra calculus integral derivative matrix equation prime theorem probability statistics rsi sharpe variance linear regression proof solve",
    "science.gguf": "physics chemistry biology circuit esp32 uart voltage ohm resistor frequency audio dsp thermodynamics quantum astronomy gravity energy",
    "general.gguf": "history geography explain summary advice plan strategy comparison overview translate write document report world facts news",
    "vibe.gguf": "story creative anime script dialogue hindi poem character fantasy world lore youtube hook dramatic narration",
    "anchor.gguf": "system architecture security audit verification safety policy protocol structure check logic reasoning foundation",
}

def embed_hash(text: str, dim: int = DIM) -> np.ndarray:
    v = np.zeros(dim, dtype=np.float32)
    words = re.findall(r"[a-z0-9_+.#-]{2,}", text.lower())
    feats = list(words) + [w[i:i+3] for w in words if len(w) >= 4 for i in range(len(w)-2)]
    for f in feats:
        h = int(hashlib.md5(f.encode("utf-8")).hexdigest()[:8], 16)
        v[h % dim] += 1.0 if ((h >> 8) & 1) else -1.0
    n = float(np.linalg.norm(v))
    return (v / n) if n > 1e-9 else v

def build_centroids():
    names = list(EXPERT_SEEDS.keys())
    return names, np.stack([embed_hash(EXPERT_SEEDS[k]) for k in names], axis=0)

def route(query: str, top_k: int = 2) -> dict:
    t0 = time.perf_counter()
    names, mat = build_centroids()
    sims = mat @ embed_hash(query)
    logits = (sims * 8.0) - float(np.max(sims * 8.0))
    ex = np.exp(logits); probs = ex / float(np.sum(ex))
    order = np.argsort(sims)[::-1][:max(1, int(top_k))]
    return {"query": query, "ms": round((time.perf_counter()-t0)*1000, 3),
            "selected": [{"expert": names[i], "cosine": round(float(sims[i]), 4), "weight": round(float(probs[i]), 4)} for i in order]}

def build_franken_plan(base: str = "anchor.gguf", donor_a: str = "math.gguf", donor_b: str = "vibe.gguf", layers: int = 28) -> dict:
    WEIGHTS_DIR.mkdir(parents=True, exist_ok=True)
    plan = ([{"layer": l, "op": "passthrough", "source": base} for l in range(8)]
            + [{"layer": l, "op": "ties", "base": base, "donors": [donor_a, donor_b], "density": 0.6, "lam": 0.9} for l in range(8, 20)]
            + [{"layer": l, "op": "slerp", "a": donor_a, "b": donor_b, "t": 0.45} for l in range(20, int(layers))])
    p = WEIGHTS_DIR / "franken_qwen2_L28.json"
    p.write_text(json.dumps({"family": "qwen2_d1536_L28_h12", "total_layers": layers, "plan": plan}, indent=2), encoding="utf-8")
    chakra.audit_log("FRANKEN_PLAN_CREATED", {"file": p.name, "layers": layers})
    return {"file": str(p.relative_to(ROOT)), "layers": layers, "stages": {"passthrough": 8, "ties": 12, "slerp": layers - 20}}

def export_gate_shard() -> dict:
    names, mat = build_centroids()
    return weight_graft.save_graft_shard("moe_gate_6x256", mat, {"experts": names, "dim": DIM})

def selftest() -> dict:
    rc, rm, rs, rv = route("debug c++ elf binary hex assembly"), route("solve integral matrix derivative equation"), route("esp32 uart voltage circuit ohm physics"), route("write dramatic hindi anime fantasy story")
    fp, sh = build_franken_plan(), export_gate_shard()
    ok = (rc["selected"][0]["expert"]=="ds-coder.gguf" and rm["selected"][0]["expert"]=="math.gguf"
          and rs["selected"][0]["expert"]=="science.gguf" and rv["selected"][0]["expert"]=="vibe.gguf"
          and sh["cos"] > 0.70 and fp["layers"] == 28)
    return {"selftest_passed": ok, "routes": {"code": rc["selected"][0], "math": rm["selected"][0],
            "science": rs["selected"][0], "vibe": rv["selected"][0]}, "gate_shard": sh, "franken_plan": fp}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "route": print(json.dumps(route(" ".join(sys.argv[2:])), indent=2))
    elif cmd == "franken": print(json.dumps(build_franken_plan(), indent=2))
    else: print("Commands: selftest | route <query> | franken")

if __name__ == "__main__": main()
