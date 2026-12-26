#!/usr/bin/env python3
"""GLUTTONY — Phase 6: Training-Free Weight Surgery I (SLERP / TIES / DARE + GGUF Family Scanner)"""
import hashlib, json, math, struct, sys
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra

OUT_DIR = ROOT / "vault" / "weights"

def slerp(w0: np.ndarray, w1: np.ndarray, t: float = 0.5) -> np.ndarray:
    a, b = w0.astype(np.float32).ravel(), w1.astype(np.float32).ravel()
    na, nb = float(np.linalg.norm(a)), float(np.linalg.norm(b))
    if na < 1e-12 or nb < 1e-12: return ((1.0 - t) * w0 + t * w1).astype(np.float32)
    dot = float(np.clip(np.dot(a / na, b / nb), -1.0, 1.0))
    if abs(dot) > 0.9995: out = (1.0 - t) * a + t * b
    else:
        om = math.acos(dot); so = math.sin(om)
        out = (math.sin((1.0 - t) * om) / so) * a + (math.sin(t * om) / so) * b
    return out.reshape(w0.shape).astype(np.float32)

def ties_merge(base: np.ndarray, donors: list, density: float = 0.5, lam: float = 1.0) -> np.ndarray:
    b, deltas = base.astype(np.float32), []
    for d in donors:
        delta = d.astype(np.float32) - b
        if 0.0 < density < 1.0:
            flat = np.abs(delta).ravel(); k = max(1, int(round(flat.size * density)))
            thresh = np.partition(flat, flat.size - k)[flat.size - k]
            delta = np.where(np.abs(delta) >= thresh, delta, 0.0)
        deltas.append(delta)
    stack = np.stack(deltas, axis=0)
    sgn = np.sign(np.sum(stack, axis=0))
    aligned = (np.sign(stack) == sgn) & (stack != 0)
    cnt = np.sum(aligned, axis=0)
    merged = np.where(cnt > 0, np.sum(np.where(aligned, stack, 0.0), axis=0) / np.maximum(cnt, 1), 0.0)
    return (b + lam * merged).astype(np.float32)

def dare_merge(base: np.ndarray, donors: list, drop_rate: float = 0.5, seed: int = 42) -> np.ndarray:
    b, rng = base.astype(np.float32), np.random.default_rng(seed)
    sc, acc = 1.0 / max(1e-6, 1.0 - drop_rate), np.zeros_like(b, dtype=np.float32)
    for d in donors:
        delta = d.astype(np.float32) - b
        acc += np.where(rng.random(delta.shape) >= drop_rate, delta * sc, 0.0)
    return (b + acc / max(1, len(donors))).astype(np.float32)

def pack_b158(w: np.ndarray) -> dict:
    arr = w.astype(np.float32).ravel()
    gamma = float(np.mean(np.abs(arr))) if arr.size else 0.0
    if gamma < 1e-12: trits, cos, snr = np.zeros(arr.size, dtype=np.int8), 1.0, 99.0
    else:
        trits = np.clip(np.round(arr / gamma), -1, 1).astype(np.int8)
        rec = trits.astype(np.float32) * gamma
        nr, na = float(np.linalg.norm(rec)), float(np.linalg.norm(arr))
        cos = float(np.dot(arr, rec) / (na * nr)) if (na > 0 and nr > 0) else 0.0
        err, sig = float(np.mean((arr - rec) ** 2)), float(np.mean(arr ** 2))
        snr = 10.0 * math.log10(sig / max(err, 1e-12)) if sig > 0 else 0.0
    pad = (-trits.size) % 4
    tp = np.pad(trits + 1, (0, pad), constant_values=1).astype(np.uint8).reshape(-1, 4)
    packed = (tp[:,0] | (tp[:,1]<<2) | (tp[:,2]<<4) | (tp[:,3]<<6)).tobytes()
    return {"gamma": round(gamma, 6), "n": int(arr.size), "cos": round(cos, 4), "snr_db": round(snr, 2),
            "sparsity_pct": round(float(np.mean(trits == 0)) * 100.0, 2), "packed_bytes": packed}

def _read_str(f) -> str: return f.read(struct.unpack("<Q", f.read(8))[0]).decode("utf-8", errors="ignore")
def _skip_val(f, vt: int):
    fx = {0:1,1:1,2:2,3:2,4:4,5:4,6:4,7:1,10:8,11:8,12:8}
    if vt in fx: return f.read(fx[vt])
    if vt == 8: return _read_str(f)
    if vt == 9:
        et, cnt = struct.unpack("<IQ", f.read(12))
        for _ in range(cnt): _skip_val(f, et)
        return None
    raise ValueError(f"unknown gguf vtype {vt}")

def inspect_gguf(path: Path) -> dict:
    with path.open("rb") as f:
        if f.read(4) != b"GGUF": return {"valid": False, "file": path.name}
        ver, nt, nkv = struct.unpack("<IQQ", f.read(20))
        arch, embd, layers, heads = "unknown", 0, 0, 0
        for _ in range(nkv):
            k, vt = _read_str(f), struct.unpack("<I", f.read(4))[0]
            if k == "general.architecture" and vt == 8: arch = _read_str(f)
            elif k.endswith(".embedding_length") and vt in (4,5,10):
                raw = _skip_val(f, vt); embd = struct.unpack("<I" if len(raw)==4 else "<Q", raw)[0]
            elif k.endswith(".block_count") and vt in (4,5,10):
                raw = _skip_val(f, vt); layers = struct.unpack("<I" if len(raw)==4 else "<Q", raw)[0]
            elif k.endswith(".attention.head_count") and vt in (4,5,10):
                raw = _skip_val(f, vt); heads = struct.unpack("<I" if len(raw)==4 else "<Q", raw)[0]
            else: _skip_val(f, vt)
    return {"valid": True, "file": path.name, "arch": arch, "embd": embd, "layers": layers,
            "heads": heads, "tensors": nt, "mb": round(path.stat().st_size/(1024*1024), 2)}

def scan_families(model_dir: str) -> dict:
    p = Path(model_dir).expanduser()
    if not p.exists(): return {"error": f"not_found:{model_dir}"}
    groups = {}
    for f in sorted(p.glob("*.gguf")):
        info = inspect_gguf(f)
        if not info.get("valid"): continue
        groups.setdefault(f"{info['arch']}_d{info['embd']}_L{info['layers']}_h{info['heads']}", []).append(info)
    return {"model_dir": str(p), "families": groups, "graftable_families": [k for k, v in groups.items() if len(v) >= 2]}

def save_graft_shard(name: str, w: np.ndarray, meta: dict) -> dict:
    OUT_DIR.mkdir(parents=True, exist_ok=True); p158 = pack_b158(w); out_file = OUT_DIR / f"{name}.trw158"
    hdr = json.dumps({**meta, "gamma": p158["gamma"], "n": p158["n"], "cos": p158["cos"], "snr_db": p158["snr_db"]}).encode("utf-8")
    blob = b"TRW158\x00\x01" + struct.pack("<I", len(hdr)) + hdr + p158["packed_bytes"]
    out_file.write_bytes(blob); sha = hashlib.sha256(blob).hexdigest()[:16]
    chakra.audit_log("WEIGHT_GRAFT_SHARD", {"file": out_file.name, "sha": sha, "cos": p158["cos"], "bytes": len(blob)})
    return {"file": str(out_file.relative_to(ROOT)), "bytes": len(blob), "sha": sha,
            "gamma": p158["gamma"], "cos": p158["cos"], "snr_db": p158["snr_db"], "sparsity_pct": p158["sparsity_pct"]}

def selftest() -> dict:
    rng = np.random.default_rng(7)
    base = rng.normal(0.0, 0.5, size=(64, 64)).astype(np.float32)
    m1, m2 = base + rng.normal(0.0, 0.15, size=(64, 64)).astype(np.float32), base + rng.normal(0.0, 0.15, size=(64, 64)).astype(np.float32)
    ws, wt, wd = slerp(m1, m2, 0.5), ties_merge(base, [m1, m2], 0.5, 1.0), dare_merge(base, [m1, m2], 0.5, 42)
    sh = save_graft_shard("selftest_ties", wt, {"method": "ties", "shape": [64, 64]})
    (ROOT / sh["file"]).unlink(missing_ok=True)
    ok = ws.shape==base.shape and not np.isnan(ws).any() and not np.isnan(wt).any() and not np.isnan(wd).any() and sh["cos"] > 0.75
    return {"selftest_passed": ok, "slerp_norm": round(float(np.linalg.norm(ws)), 4),
            "ties_norm": round(float(np.linalg.norm(wt)), 4), "dare_norm": round(float(np.linalg.norm(wd)), 4),
            "b158_cos": sh["cos"], "b158_snr_db": sh["snr_db"], "b158_sparsity_pct": sh["sparsity_pct"]}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "scan" and len(sys.argv) >= 3: print(json.dumps(scan_families(sys.argv[2]), indent=2))
    else: print("Commands: selftest | scan <gguf_dir>")

if __name__ == "__main__": main()
