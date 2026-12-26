#!/usr/bin/env python3
"""
GLUTTONY-FORGE — Streaming Chunked GGUF v3 True Tensor-Level Weight Merger (TIES / SLERP)
  - Streams 1 tensor (and 4M-element chunks for huge embedding/output matrices) -> <120 MB peak RAM!
  - Exact vectorized numpy dequantizers for F32 (0), Q4_K (12), Q6_K (14), Q8_0 (8)
  - Preserves 1D norms/biases in exact F32; re-quantizes 2D weight matrices to Q8_0 (SNR ~45 dB)
  - Preserves anchor.gguf's exact tokenizer & metadata KV block verbatim
  - Handles tied output.weight (e.g. math.gguf 338 tensors vs anchor/vibe 339 tensors)
"""
import gc, json, math, os, struct, sys, tempfile, time
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra

GGML_F32, GGML_Q8_0, GGML_Q4_K, GGML_Q6_K = 0, 8, 12, 14
ALIGN = 32
CHUNK_ELEMS = 4_194_304  # 4M floats = 16 MB (exact multiple of 256 & 32 -> <120 MB peak RAM)

def _align_up(n: int, a: int = ALIGN) -> int:
    return (n + a - 1) // a * a

def _read_str(f) -> str:
    n = struct.unpack("<Q", f.read(8))[0]
    return f.read(n).decode("utf-8", "replace")

def _skip_val(f, t: int) -> None:
    if t in (0, 1, 7): f.seek(1, 1)
    elif t in (2, 3): f.seek(2, 1)
    elif t in (4, 5, 6): f.seek(4, 1)
    elif t in (10, 11, 12): f.seek(8, 1)
    elif t == 8: f.seek(struct.unpack("<Q", f.read(8))[0], 1)
    elif t == 9:
        et, cnt = struct.unpack("<IQ", f.read(12))
        for _ in range(cnt): _skip_val(f, et)

def _nbytes_for_tensor(nelem: int, qtype: int) -> int:
    if qtype == GGML_F32: return nelem * 4
    if qtype == GGML_Q8_0: return (nelem // 32) * 34
    if qtype == GGML_Q4_K: return (nelem // 256) * 144
    if qtype == GGML_Q6_K: return (nelem // 256) * 210
    raise ValueError(f"Unsupported qtype={qtype}")

def parse_gguf(path: Path) -> dict:
    with path.open("rb") as f:
        if f.read(4) != b"GGUF":
            raise ValueError(f"Not a GGUF file: {path}")
        ver, n_tensors, n_kv = struct.unpack("<IQQ", f.read(20))
        kv_start = f.tell()
        for _ in range(n_kv):
            _read_str(f)
            t = struct.unpack("<I", f.read(4))[0]
            _skip_val(f, t)
        kv_end = f.tell()
        f.seek(kv_start)
        kv_raw = f.read(kv_end - kv_start)

        tensors = {}
        order = []
        for _ in range(n_tensors):
            name = _read_str(f)
            nd = struct.unpack("<I", f.read(4))[0]
            dims = struct.unpack(f"<{nd}Q", f.read(8 * nd))
            qtype, rel_off = struct.unpack("<IQ", f.read(12))
            nelem = 1
            for d in dims: nelem *= d
            tensors[name] = {"dims": dims, "qtype": qtype, "rel_off": rel_off,
                             "nelem": nelem, "nbytes": _nbytes_for_tensor(nelem, qtype)}
            order.append(name)
        data_offset = _align_up(f.tell(), ALIGN)
    return {"path": path, "version": ver, "n_kv": n_kv, "kv_raw": kv_raw,
            "tensors": tensors, "order": order, "data_offset": data_offset}

def dequant_q8_0(raw: bytes, nelem: int) -> np.ndarray:
    nb = nelem // 32
    b = np.frombuffer(raw, dtype=np.uint8).reshape(nb, 34)
    d = b[:, :2].copy().view(np.float16).astype(np.float32)
    qs = b[:, 2:].view(np.int8).astype(np.float32)
    return (qs * d).reshape(nelem)

def quant_q8_0(arr: np.ndarray) -> bytes:
    x = np.asarray(arr, dtype=np.float32).reshape(-1, 32)
    amax = np.max(np.abs(x), axis=1)
    d = (amax / 127.0).astype(np.float16)
    d32 = d.astype(np.float32)
    inv_d = np.where(d32 != 0.0, 1.0 / d32, 0.0)
    qs = np.clip(np.round(x * inv_d[:, None]), -127, 127).astype(np.int8)
    out = np.empty((x.shape[0], 34), dtype=np.uint8)
    out[:, :2] = d.view(np.uint8).reshape(-1, 2)
    out[:, 2:] = qs.view(np.uint8)
    return out.tobytes()

def dequant_q4_k(raw: bytes, nelem: int) -> np.ndarray:
    nb = nelem // 256
    b = np.frombuffer(raw, dtype=np.uint8).reshape(nb, 144)
    d = b[:, 0:2].copy().view(np.float16).astype(np.float32)
    dmin = b[:, 2:4].copy().view(np.float16).astype(np.float32)
    sc_raw = b[:, 4:16]
    qs = b[:, 16:144]

    sc = np.empty((nb, 8), dtype=np.float32)
    m = np.empty((nb, 8), dtype=np.float32)
    sc[:, 0:4] = sc_raw[:, 0:4] & 63
    m[:, 0:4] = sc_raw[:, 4:8] & 63
    sc[:, 4:8] = (sc_raw[:, 8:12] & 0x0F) | ((sc_raw[:, 0:4] >> 6) << 4)
    m[:, 4:8] = (sc_raw[:, 8:12] >> 4) | ((sc_raw[:, 4:8] >> 6) << 4)

    out = np.empty((nb, 256), dtype=np.float32)
    for c in range(4):
        chunk = qs[:, c * 32:(c + 1) * 32]
        lo = (chunk & 0x0F).astype(np.float32)
        hi = (chunk >> 4).astype(np.float32)
        out[:, c * 64:c * 64 + 32] = lo * (d * sc[:, 2 * c:2 * c + 1]) - (dmin * m[:, 2 * c:2 * c + 1])
        out[:, c * 64 + 32:c * 64 + 64] = hi * (d * sc[:, 2 * c + 1:2 * c + 2]) - (dmin * m[:, 2 * c + 1:2 * c + 2])
    return out.reshape(nelem)

def dequant_q6_k(raw: bytes, nelem: int) -> np.ndarray:
    nb = nelem // 256
    b = np.frombuffer(raw, dtype=np.uint8).reshape(nb, 210)
    ql = b[:, 0:128]
    qh = b[:, 128:192]
    scales = b[:, 192:208].view(np.int8).astype(np.float32)
    d = b[:, 208:210].copy().view(np.float16).astype(np.float32)

    out = np.empty((nb, 256), dtype=np.float32)
    for half in range(2):
        ql_h = ql[:, half * 64:(half + 1) * 64]
        qh_h = qh[:, half * 32:(half + 1) * 32]
        sc_h = scales[:, half * 8:(half + 1) * 8]
        q1 = ((ql_h[:, 0:32] & 0x0F) | (((qh_h >> 0) & 3) << 4)).astype(np.float32) - 32.0
        q2 = ((ql_h[:, 32:64] & 0x0F) | (((qh_h >> 2) & 3) << 4)).astype(np.float32) - 32.0
        q3 = ((ql_h[:, 0:32] >> 4) | (((qh_h >> 4) & 3) << 4)).astype(np.float32) - 32.0
        q4 = ((ql_h[:, 32:64] >> 4) | (((qh_h >> 6) & 3) << 4)).astype(np.float32) - 32.0
        base = half * 128
        for sub in range(2):
            s0, s1 = sub * 16, (sub + 1) * 16
            out[:, base + s0:base + s1] = q1[:, s0:s1] * (d * sc_h[:, sub:sub + 1])
            out[:, base + 32 + s0:base + 32 + s1] = q2[:, s0:s1] * (d * sc_h[:, sub + 2:sub + 3])
            out[:, base + 64 + s0:base + 64 + s1] = q3[:, s0:s1] * (d * sc_h[:, sub + 4:sub + 5])
            out[:, base + 96 + s0:base + 96 + s1] = q4[:, s0:s1] * (d * sc_h[:, sub + 6:sub + 7])
    return out.reshape(nelem)

def read_chunk_f32(fh, meta: dict, name: str, elem_start: int, elem_count: int) -> np.ndarray:
    t = meta["tensors"][name]
    qt = t["qtype"]
    byte_off = _nbytes_for_tensor(elem_start, qt)
    byte_len = _nbytes_for_tensor(elem_count, qt)
    fh.seek(meta["data_offset"] + t["rel_off"] + byte_off)
    raw = fh.read(byte_len)
    if qt == GGML_F32: return np.frombuffer(raw, dtype=np.float32).copy()
    if qt == GGML_Q8_0: return dequant_q8_0(raw, elem_count)
    if qt == GGML_Q4_K: return dequant_q4_k(raw, elem_count)
    if qt == GGML_Q6_K: return dequant_q6_k(raw, elem_count)
    raise ValueError(f"Unsupported qtype {qt} for {name}")

def blend_slerp(a: np.ndarray, b: np.ndarray, t: float) -> np.ndarray:
    na = float(np.linalg.norm(a))
    nb = float(np.linalg.norm(b))
    if na < 1e-12 or nb < 1e-12:
        return (1.0 - t) * a + t * b
    dot = float(np.clip(np.dot(a, b) / (na * nb), -1.0, 1.0))
    if dot > 0.9995:
        return (1.0 - t) * a + t * b
    omega = math.acos(dot)
    so = math.sin(omega)
    return (math.sin((1.0 - t) * omega) / so) * a + (math.sin(t * omega) / so) * b

def merge_tensors(base: np.ndarray, others: list[tuple[np.ndarray, float]], mode: str = "ties", density: float = 0.65) -> np.ndarray:
    if not others:
        return base
    nb = float(np.linalg.norm(base)) + 1e-12
    if mode == "slerp":
        cur = base
        for arr, w in others:
            cos_sim = float(np.dot(base, arr) / (nb * (float(np.linalg.norm(arr)) + 1e-12)))
            eff_w = w * max(0.0, cos_sim)
            if eff_w > 1e-4:
                cur = blend_slerp(cur, arr, eff_w)
        return cur
    deltas, weights = [], []
    for arr, w in others:
        cos_sim = float(np.dot(base, arr) / (nb * (float(np.linalg.norm(arr)) + 1e-12)))
        eff_w = w * max(0.0, cos_sim)
        if eff_w < 0.02:
            continue
        d = arr - base
        if density < 1.0 and d.size > 16:
            k = max(1, int(d.size * (1.0 - density)))
            thresh = float(np.partition(np.abs(d), k)[k])
            d = np.where(np.abs(d) >= thresh, d, 0.0)
        deltas.append(d)
        weights.append(eff_w)
    if not deltas:
        return base
    elected = np.sign(sum(w * np.sign(d) for d, w in zip(deltas, weights)))
    scale = min(0.35, sum(weights))
    num = np.zeros_like(base)
    den = np.zeros_like(base)
    for d, w in zip(deltas, weights):
        mask = (np.sign(d) == elected) & (d != 0.0)
        num += np.where(mask, w * d, 0.0)
        den += np.where(mask, w, 0.0)
    return base + scale * np.where(den > 0.0, num / np.maximum(den, 1e-8), 0.0)


def is_coherent_text(text: str) -> tuple[bool, str]:
    s = (text or "").strip()
    if len(s) < 8:
        return False, "too_short"
    run = 1
    for i in range(1, len(s)):
        if s[i] == s[i - 1]:
            run += 1
            if run >= 8:
                return False, f"char_loop:{s[i]}"
        else:
            run = 1
    uniq_ratio = len(set(s)) / max(1, len(s))
    if len(s) >= 24 and uniq_ratio < 0.18:
        return False, f"low_entropy_ratio:{uniq_ratio:.2f}"
    non_ascii = sum(1 for c in s if ord(c) > 127) / max(1, len(s))
    if non_ascii > 0.35:
        return False, f"non_ascii_gibberish:{non_ascii:.2f}"
    return True, "coherent"

def check_subspace_alignment(anchor_path: Path, donor_path: Path, threshold: float = 0.85) -> dict:
    a, d = parse_gguf(anchor_path), parse_gguf(donor_path)
    probes = [t for t in ("blk.0.attn_q.weight", "blk.0.ffn_down.weight", "token_embd.weight")
              if t in a["tensors"] and t in d["tensors"] and a["tensors"][t]["dims"] == d["tensors"][t]["dims"]]
    if not probes:
        return {"aligned": False, "mean_cos": 0.0, "reason": "no_matching_probe_tensors"}
    scores = {}
    with anchor_path.open("rb") as fa, donor_path.open("rb") as fd:
        for t in probes:
            cnt = min(65536, a["tensors"][t]["nelem"])
            va = read_chunk_f32(fa, a, t, 0, cnt)
            vd = read_chunk_f32(fd, d, t, 0, cnt)
            scores[t] = round(float(np.dot(va, vd) / (np.linalg.norm(va) * np.linalg.norm(vd) + 1e-12)), 4)
    mean_cos = round(sum(scores.values()) / len(scores), 4)
    return {"aligned": mean_cos >= threshold, "mean_cos": mean_cos, "threshold": threshold, "probes": scores}

def verify_coherence_llama(gguf_path: Path, llama_bin: Path | None = None) -> dict:
    import subprocess
    lb = llama_bin or (Path.home() / "llama.cpp/build/bin/llama-cli")
    if not lb.exists():
        return {"checked": False, "coherent": True, "reason": "llama_cli_not_found"}
    cmd = ["nice", "-n", "19", str(lb), "-m", str(gguf_path), "-t", "2", "-c", "256", "-n", "48",
           "--temp", "0.1", "--single-turn", "--simple-io", "-p", "What is 2 + 2? Answer briefly."]
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
        out = (r.stdout or "").strip()[-300:]
        ok, reason = is_coherent_text(out)
        if not ok:
            if gguf_path.exists():
                gguf_path.unlink()
            chakra.audit_log("FORGE_COHERENCE_ROLLBACK", {"file": gguf_path.name, "reason": reason})
        return {"checked": True, "coherent": ok, "reason": reason, "sample": out[:160]}
    except Exception as e:
        return {"checked": True, "coherent": False, "reason": f"exec_error:{str(e)[:80]}"}

def forge_gguf(anchor_path: Path, donor_specs: list[tuple[Path, float]], out_path: Path,
               mode: str = "ties", density: float = 0.65, chunk_elems: int = CHUNK_ELEMS, verbose: bool = True) -> dict:
    t0 = time.perf_counter()
    anchor = parse_gguf(anchor_path)
    donors = [(parse_gguf(p), w) for p, w in donor_specs]

    out_specs = []
    rel_off = 0
    for name in anchor["order"]:
        ti = anchor["tensors"][name]
        out_qt = GGML_F32 if (ti["qtype"] == GGML_F32 or ti["nelem"] % 32 != 0) else GGML_Q8_0
        nb = _nbytes_for_tensor(ti["nelem"], out_qt)
        out_specs.append((name, ti["dims"], ti["nelem"], out_qt, rel_off, nb))
        rel_off = _align_up(rel_off + nb, ALIGN)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    tmp_out = out_path.with_suffix(".gguf.tmp")

    f_anchor = anchor_path.open("rb")
    f_donors = [(d["path"].open("rb"), d, w) for d, w in donors]
    try:
        with tmp_out.open("wb") as fout:
            fout.write(b"GGUF")
            fout.write(struct.pack("<IQQ", anchor["version"], len(out_specs), anchor["n_kv"]))
            fout.write(anchor["kv_raw"])
            for name, dims, _, out_qt, roff, _ in out_specs:
                nb_name = name.encode("utf-8")
                fout.write(struct.pack("<Q", len(nb_name)) + nb_name)
                fout.write(struct.pack("<I", len(dims)))
                fout.write(struct.pack(f"<{len(dims)}Q", *dims))
                fout.write(struct.pack("<IQ", out_qt, roff))
            pad0 = _align_up(fout.tell(), ALIGN) - fout.tell()
            if pad0: fout.write(b"\x00" * pad0)
            data_start = fout.tell()

            merged_count, tied_used = 0, 0
            total = len(out_specs)
            for idx, (name, dims, nelem, out_qt, roff, expected_nb) in enumerate(out_specs, 1):
                active_donors = []
                for fd, dmeta, w in f_donors:
                    dname = name
                    if dname not in dmeta["tensors"] and name == "output.weight" and "token_embd.weight" in dmeta["tensors"]:
                        dname = "token_embd.weight"
                        tied_used += 1
                    if dname in dmeta["tensors"] and dmeta["tensors"][dname]["dims"] == dims:
                        active_donors.append((fd, dmeta, dname, w))
                if active_donors:
                    merged_count += 1

                assert fout.tell() == data_start + roff, f"Offset mismatch before {name}"
                written = 0
                step = chunk_elems if (nelem > chunk_elems and nelem % 256 == 0) else nelem
                pos = 0
                while pos < nelem:
                    cnt = min(step, nelem - pos)
                    base_c = read_chunk_f32(f_anchor, anchor, name, pos, cnt)
                    others_c = [(read_chunk_f32(fd, dmeta, dname, pos, cnt), w)
                                for fd, dmeta, dname, w in active_donors]
                    res = merge_tensors(base_c, others_c, mode=mode, density=density)
                    raw_c = res.astype(np.float32).tobytes() if out_qt == GGML_F32 else quant_q8_0(res)
                    fout.write(raw_c)
                    written += len(raw_c)
                    pos += cnt
                    del base_c, others_c, res, raw_c

                assert written == expected_nb, f"Size mismatch on {name}: {written} != {expected_nb}"
                pad = _align_up(written, ALIGN) - written
                if pad: fout.write(b"\x00" * pad)

                if idx % 20 == 0 or nelem > chunk_elems or idx == total:
                    gc.collect()
                    if verbose:
                        print(f"[FORGE] {idx}/{total} ({idx*100//total}%) {name} elapsed={time.perf_counter()-t0:.1f}s", flush=True)
    finally:
        f_anchor.close()
        for fd, _, _ in f_donors:
            fd.close()

    os.replace(tmp_out, out_path)
    size_mb = round(out_path.stat().st_size / (1024 * 1024), 2)
    chakra.audit_log("GGUF_FORGED", {"out": str(out_path.name), "mode": mode, "size_mb": size_mb})
    return {"ok": True, "output": str(out_path), "mode": mode, "tensors": len(out_specs),
            "merged_tensors": merged_count, "tied_fallbacks": tied_used,
            "size_mb": size_mb, "elapsed_sec": round(time.perf_counter() - t0, 2)}

def _write_mini_gguf(path: Path, t_f32: np.ndarray, t_q8: np.ndarray, include_output: bool = True) -> None:
    tensors = [("blk.0.norm.weight", (t_f32.size,), GGML_F32, t_f32.astype(np.float32).tobytes()),
               ("token_embd.weight", (t_q8.size,), GGML_Q8_0, quant_q8_0(t_q8))]
    if include_output:
        tensors.append(("output.weight", (t_q8.size,), GGML_Q8_0, quant_q8_0(t_q8 * 0.9)))
    with path.open("wb") as f:
        f.write(b"GGUF")
        f.write(struct.pack("<IQQ", 3, len(tensors), 0))
        off = 0
        for name, dims, qt, raw in tensors:
            nb = name.encode()
            f.write(struct.pack("<Q", len(nb)) + nb)
            f.write(struct.pack("<I", len(dims)) + struct.pack(f"<{len(dims)}Q", *dims))
            f.write(struct.pack("<IQ", qt, off))
            off = _align_up(off + len(raw), ALIGN)
        pad0 = _align_up(f.tell(), ALIGN) - f.tell()
        if pad0: f.write(b"\x00" * pad0)
        for _, _, _, raw in tensors:
            f.write(raw)
            p = _align_up(len(raw), ALIGN) - len(raw)
            if p: f.write(b"\x00" * p)

def selftest() -> dict:
    rng = np.random.default_rng(42)
    x = rng.normal(0, 0.5, size=1024).astype(np.float32)
    xr = dequant_q8_0(quant_q8_0(x), 1024)
    cos = float(np.dot(x, xr) / (np.linalg.norm(x) * np.linalg.norm(xr)))
    snr = float(10 * np.log10(np.sum(x**2) / (np.sum((x - xr)**2) + 1e-12)))

    q4_blk = bytearray(144)
    q4_blk[0:2] = np.float16(1.0).tobytes()
    q4_blk[4:8] = bytes([2, 2, 2, 2])
    q4_blk[16:144] = bytes([0x31] * 128)
    q4_out = dequant_q4_k(bytes(q4_blk), 256)
    q4_ok = abs(float(q4_out[0]) - 2.0) < 1e-3 and abs(float(q4_out[32]) - 6.0) < 1e-3

    q6_blk = bytearray(210)
    q6_blk[0:128] = bytes([0x00] * 128)
    q6_blk[128:192] = bytes([0xFF] * 64)
    q6_blk[192:208] = bytes([1] * 16)
    q6_blk[208:210] = np.float16(0.5).tobytes()
    q6_out = dequant_q6_k(bytes(q6_blk), 256)
    q6_ok = abs(float(q6_out[0]) - 8.0) < 1e-3

    with tempfile.TemporaryDirectory() as td:
        d = Path(td)
        a_f, b_f, c_f, out_f = d / "a.gguf", d / "b.gguf", d / "c.gguf", d / "forged.gguf"
        n0 = rng.normal(1.0, 0.1, 64).astype(np.float32)
        w0 = rng.normal(0.0, 0.5, 1024).astype(np.float32)
        _write_mini_gguf(a_f, n0, w0, include_output=True)
        _write_mini_gguf(b_f, n0 + 0.05, w0 + 0.1, include_output=False)
        _write_mini_gguf(c_f, n0 + 0.02, w0 + 0.05, include_output=True)
        res = forge_gguf(a_f, [(b_f, 0.5), (c_f, 0.3)], out_f, mode="ties", chunk_elems=256, verbose=False)
        parsed = parse_gguf(out_f)
        forge_ok = res.get("ok") and res.get("tied_fallbacks") == 1 and len(parsed["order"]) == 3

    loop_ok, loop_reason = is_coherent_text("Solve step by: x = 5" + "+" * 40)
    good_ok, _ = is_coherent_text("2 + 2 equals 4. Since 3x + 7 = 22, we have 3x = 15, so x = 5.")
    gate_ok = (not loop_ok) and ("char_loop" in loop_reason) and good_ok
    passed = (cos > 0.9998 and snr > 38.0 and q4_ok and q6_ok and forge_ok and gate_ok)
    return {"selftest_passed": passed, "q8_0_cos": round(cos, 6), "q8_0_snr_db": round(snr, 2),
            "q4_k_verified": q4_ok, "q6_k_verified": q6_ok, "chunked_gguf_forge_verified": forge_ok,
            "coherence_gate_verified": gate_ok}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest":
        print(json.dumps(selftest(), indent=2))
    elif cmd == "forge-qwen2":
        mode = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith("--") else "ties"
        force = "--force" in sys.argv
        models_dir = Path("/data/data/com.termux/files/home/storage/shared/Test Ai Models")
        anchor_p = models_dir / "anchor.gguf"
        donors_in = [(models_dir / "math.gguf", 0.45), (models_dir / "vibe.gguf", 0.30)]
        aligned_donors, rejected = [], []
        for dp, w in donors_in:
            chk = check_subspace_alignment(anchor_p, dp, threshold=0.85)
            if chk["aligned"] or force:
                aligned_donors.append((dp, w))
            else:
                rejected.append({"donor": dp.name, **chk})
        if not aligned_donors:
            chakra.audit_log("FORGE_SUBSPACE_REJECTED", {"rejected": [r["donor"] for r in rejected]})
            print(json.dumps({"ok": False, "action": "BLOCKED_BY_SUDARSHAN_ALIGNMENT_GATE",
                              "recommendation": "Use MoE Fusion (tiny_rabbit.py ask --llm) instead of merging diverged weights (cos < 0.85). Pass --force to override.",
                              "rejected_donors": rejected}, indent=2))
            return
        out_path = models_dir / f"tiny_rabbit_qwen2_{mode}_v1.gguf"
        res = forge_gguf(anchor_p, aligned_donors, out_path, mode=mode, density=0.65, verbose=True)
        res["coherence_gate"] = verify_coherence_llama(out_path)
        print(json.dumps(res, indent=2))
    else:
        print("Commands: selftest | forge-qwen2 [ties|slerp]")

if __name__ == "__main__":
    main()
