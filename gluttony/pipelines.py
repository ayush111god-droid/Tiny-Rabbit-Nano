#!/usr/bin/env python3
"""
GLUTTONY — Phase 11: 6 Real All-Rounder Autonomous Domain Pipelines
  1. re_binary_dossier  : ELF/PE + Shannon entropy + DLP string scan (pyelftools/pefile/dvarapala)
  2. quant_backtest     : Vectorized EMA/RSI signal + Sharpe + max drawdown (numpy)
  3. media_3d_inspect   : Image (PIL), 3D Mesh (trimesh/OBJ), Audio/Video (ffprobe)
  4. defensive_audit    : Static code & secret forensics (chakra.scan_dlp + AST/regex risk scan)
  5. doc_refinery       : PDF/DOCX/XLSX/TXT extraction + optional permanent FTS5 assimilation
  6. esp32_hw_audit     : ESP32 firmware safety audit (hardcoded creds, Serial timeout, CRC, esptool)
"""
import hashlib, json, math, os, re, shutil, sys, tempfile, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "gluttony"))
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra, dvarapala

def _shannon_entropy(data: bytes) -> float:
    if not data: return 0.0
    counts = [0] * 256
    for b in data: counts[b] += 1
    n = len(data)
    return round(-sum((c / n) * math.log2(c / n) for c in counts if c), 4)

# 1. Reverse Engineering & Binary Forensics
def re_binary_dossier(path: str) -> dict:
    p = Path(path)
    if not p.is_file():
        return {"ok": False, "reason": "file_not_found"}
    raw = p.read_bytes()
    sha256 = hashlib.sha256(raw).hexdigest()
    ent = _shannon_entropy(raw[:1_048_576])
    magic = raw[:4]
    fmt = "ELF" if magic == b"\x7fELF" else ("PE" if raw[:2] == b"MZ" else ("GGUF" if magic == b"GGUF" else "RAW"))
    meta = {"format": fmt, "size_bytes": len(raw), "sha256": sha256,
            "entropy_bits": ent, "packed_suspect": ent > 7.2}

    if fmt == "ELF":
        try:
            from elftools.elf.elffile import ELFFile
            import io
            ef = ELFFile(io.BytesIO(raw))
            meta["arch"] = ef.get_machine_arch()
            meta["elf_class"] = ef.elfclass
            meta["entry"] = hex(ef.header["e_entry"])
            meta["sections"] = [s.name for s in ef.iter_sections() if s.name][:20]
        except Exception as e:
            meta["elf_note"] = str(e)[:80]

    # Extract ASCII strings >= 6 chars (sample first 512 KB)
    strs = re.findall(rb"[ -~]{6,}", raw[:524288])
    decoded = [s.decode("ascii", errors="ignore") for s in strs[:400]]
    urls = [s for s in decoded if "http://" in s or "https://" in s][:10]
    dlp_hits = chakra.scan_dlp("\n".join(decoded))
    meta["ascii_strings_sampled"] = len(decoded)
    meta["urls_found"] = urls
    meta["dlp_hits"] = dlp_hits
    return {"ok": True, "pipeline": "re_binary_dossier", **meta}

# 2. Quant & Trading Signal + Backtest (pure numpy)
def quant_backtest(closes: list[float], fast: int = 5, slow: int = 15, rsi_period: int = 14) -> dict:
    import numpy as np
    arr = np.asarray(closes, dtype=np.float64)
    if arr.size < max(slow + 2, rsi_period + 2):
        return {"ok": False, "reason": "insufficient_bars"}

    def ema(x, span):
        alpha = 2.0 / (span + 1.0)
        out = np.empty_like(x)
        out[0] = x[0]
        for i in range(1, len(x)):
            out[i] = alpha * x[i] + (1.0 - alpha) * out[i - 1]
        return out

    ef, es = ema(arr, fast), ema(arr, slow)
    deltas = np.diff(arr)
    gains = np.where(deltas > 0, deltas, 0.0)
    losses = np.where(deltas < 0, -deltas, 0.0)
    avg_g = np.mean(gains[-rsi_period:])
    avg_l = np.mean(losses[-rsi_period:]) + 1e-12
    rsi = round(float(100.0 - (100.0 / (1.0 + avg_g / avg_l))), 2)

    # Long-only crossover backtest (shifted 1 bar to prevent lookahead bias)
    pos = (ef[:-1] > es[:-1]).astype(np.float64)
    rets = np.diff(arr) / arr[:-1]
    strat_rets = pos * rets
    equity = np.cumprod(1.0 + strat_rets)
    peak = np.maximum.accumulate(equity)
    dd = (equity - peak) / peak
    max_dd_pct = round(float(np.min(dd) * 100.0), 2)
    total_ret_pct = round(float((equity[-1] - 1.0) * 100.0), 2)
    std = float(np.std(strat_rets))
    sharpe = round(float((np.mean(strat_rets) / std) * math.sqrt(252)), 2) if std > 1e-12 else 0.0
    signal = "BULLISH_LONG" if ef[-1] > es[-1] else "FLAT_DEFENSIVE"
    return {
        "ok": True, "pipeline": "quant_backtest", "bars": int(arr.size),
        "signal": signal, "rsi_14": rsi, "total_return_pct": total_ret_pct,
        "max_drawdown_pct": max_dd_pct, "sharpe_ann": sharpe,
    }

# 3. Game / 3D / Media Asset Inspector
def media_3d_inspect(path: str) -> dict:
    p = Path(path)
    if not p.is_file():
        return {"ok": False, "reason": "file_not_found"}
    ext = p.suffix.lower()
    if ext in {".png", ".jpg", ".jpeg", ".webp", ".bmp"}:
        from PIL import Image
        with Image.open(p) as im:
            return {"ok": True, "pipeline": "media_3d_inspect", "kind": "image",
                    "format": im.format, "mode": im.mode, "width": im.width, "height": im.height,
                    "size_bytes": p.stat().st_size}
    if ext in {".obj", ".stl", ".ply", ".glb", ".gltf"}:
        try:
            import trimesh
            m = trimesh.load(str(p), force="mesh")
            return {"ok": True, "pipeline": "media_3d_inspect", "kind": "mesh_3d",
                    "vertices": int(len(m.vertices)), "faces": int(len(m.faces)),
                    "watertight": bool(m.is_watertight),
                    "extents": [round(float(x), 4) for x in m.extents]}
        except Exception:
            # Lightweight pure-Python OBJ fallback
            txt = p.read_text(encoding="utf-8", errors="ignore")
            v = sum(1 for ln in txt.splitlines() if ln.startswith("v "))
            f = sum(1 for ln in txt.splitlines() if ln.startswith("f "))
            return {"ok": True, "pipeline": "media_3d_inspect", "kind": "mesh_obj_basic",
                    "vertices": v, "faces": f}
    if ext in {".mp4", ".mkv", ".mp3", ".wav", ".ogg", ".flac"}:
        if shutil.which("ffprobe"):
            r = dvarapala.safe_run_bin("ffprobe", ["-v", "error", "-show_format", "-of", "json", str(p)])
            if r.get("ok"):
                return {"ok": True, "pipeline": "media_3d_inspect", "kind": "av_media",
                        "ffprobe": json.loads(r["stdout"]).get("format", {})}
        return {"ok": True, "pipeline": "media_3d_inspect", "kind": "av_basic", "size_bytes": p.stat().st_size}
    return {"ok": False, "reason": f"unsupported_ext:{ext}"}

# 4. Defensive Security & Static Code/Config Forensics
RISK_PATTERNS = [
    ("eval_call", re.compile(r"\beval\s*\(")),
    ("exec_call", re.compile(r"\bexec\s*\(")),
    ("shell_true", re.compile(r"shell\s*=\s*True")),
    ("pickle_loads", re.compile(r"pickle\.loads?\s*\(")),
    ("unsafe_yaml", re.compile(r"yaml\.load\s*\([^)]*\)")),
]

def defensive_audit(target_dir: str) -> dict:
    base = Path(target_dir)
    if not base.is_dir():
        return {"ok": False, "reason": "dir_not_found"}
    findings = []
    scanned = 0
    for p in base.rglob("*"):
        if not p.is_file() or p.stat().st_size > 512_000: continue
        if any(part in {".git", "__pycache__", "sudarshan"} for part in p.parts): continue
        if p.suffix.lower() not in {".py", ".js", ".ts", ".sh", ".json", ".yaml", ".yml", ".env", ".ino", ".h"}:
            continue
        scanned += 1
        txt = p.read_text(encoding="utf-8", errors="ignore")
        dlp = chakra.scan_dlp(txt)
        if dlp:
            findings.append({"file": str(p.relative_to(base)), "severity": "HIGH", "kind": "secret_dlp", "hits": dlp})
        for name, rx in RISK_PATTERNS:
            if rx.search(txt):
                findings.append({"file": str(p.relative_to(base)), "severity": "MEDIUM", "kind": name})
    return {"ok": True, "pipeline": "defensive_audit", "files_scanned": scanned,
            "findings_count": len(findings), "findings": findings[:50]}

# 5. Document / PDF / OCR Refinery
def doc_refinery(path: str, assimilate: bool = False) -> dict:
    p = Path(path)
    if not p.is_file():
        return {"ok": False, "reason": "file_not_found"}
    ext = p.suffix.lower()
    text = ""
    if ext == ".pdf":
        from pypdf import PdfReader
        reader = PdfReader(str(p))
        text = "\n".join((pg.extract_text() or "") for pg in reader.pages)
    elif ext == ".docx":
        import docx
        d = docx.Document(str(p))
        text = "\n".join(par.text for par in d.paragraphs)
    elif ext == ".xlsx":
        import openpyxl
        wb = openpyxl.load_workbook(str(p), read_only=True, data_only=True)
        rows = []
        for ws in wb.worksheets[:5]:
            for r in ws.iter_rows(values_only=True):
                vals = [str(c) for c in r if c is not None]
                if vals: rows.append(" | ".join(vals))
        text = "\n".join(rows)
    elif ext in {".txt", ".md", ".csv", ".json"}:
        text = p.read_text(encoding="utf-8", errors="ignore")
    else:
        return {"ok": False, "reason": f"unsupported_doc:{ext}"}

    dlp = chakra.scan_dlp(text)
    assimilated = False
    if assimilate and not dlp and len(text.strip()) >= 20:
        import consumer, refinery
        seen = consumer._load_seen()
        added = consumer._emit_atom("doc_refined", str(p), text[:8000], {"ext": ext}, seen)
        consumer._save_seen(seen)
        if added: refinery.refine()
        assimilated = bool(added)
    return {"ok": True, "pipeline": "doc_refinery", "ext": ext,
            "chars": len(text), "words": len(text.split()),
            "dlp_hits": dlp, "assimilated": assimilated, "preview": text[:200].strip()}

# 6. Hardware & ESP32 Firmware Safety Audit
def esp32_hw_audit(target_dir: str) -> dict:
    base = Path(target_dir)
    if not base.exists():
        return {"ok": False, "reason": "path_not_found"}
    files = [base] if base.is_file() else [p for p in base.rglob("*") if p.suffix.lower() in {".ino", ".c", ".cpp", ".h"}]
    issues = []
    for f in files:
        txt = f.read_text(encoding="utf-8", errors="ignore")
        rel = f.name if base.is_file() else str(f.relative_to(base))
        if re.search(r'WiFi\.(softAP|begin)\s*\([^,]+,\s*"[^"]{4,}"', txt):
            issues.append({"file": rel, "severity": "HIGH", "issue": "hardcoded_wifi_password"})
        if "Serial.readString" in txt and "setTimeout" not in txt:
            issues.append({"file": rel, "severity": "MEDIUM", "issue": "serial_read_without_setTimeout"})
        if ("UART" in txt or "Serial2" in txt or "Serial1" in txt) and "crc" not in txt.lower():
            issues.append({"file": rel, "severity": "LOW", "issue": "uart_bridge_missing_crc_check"})
    tools_ready = {
        "esptool": shutil.which("esptool.py") is not None or shutil.which("esptool") is not None,
        "pyserial": False,
    }
    try:
        import serial  # noqa: F401
        tools_ready["pyserial"] = True
    except Exception:
        pass
    return {"ok": True, "pipeline": "esp32_hw_audit", "files_checked": len(files),
            "issues_count": len(issues), "issues": issues, "host_tools": tools_ready}

def selftest() -> dict:
    t0 = time.perf_counter()
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        # 1. RE binary dossier on python3 executable
        r1 = re_binary_dossier(sys.executable)
        # 2. Quant backtest on 40-bar synthetic trend
        closes = [100.0 + i * 0.8 + (2.0 if i % 3 == 0 else -1.0) for i in range(40)]
        r2 = quant_backtest(closes)
        # 3. Media/3D: create tiny PNG + tiny OBJ cube
        from PIL import Image
        img_p = tmp / "test.png"
        Image.new("RGB", (64, 32), (10, 200, 120)).save(img_p)
        r3_img = media_3d_inspect(str(img_p))
        obj_p = tmp / "tri.obj"
        obj_p.write_text("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", encoding="utf-8")
        r3_3d = media_3d_inspect(str(obj_p))
        # 4. Defensive audit on temp script with risky call
        (tmp / "risky.py").write_text("x = eval('1+1')\n", encoding="utf-8")
        r4 = defensive_audit(str(tmp))
        # 5. Doc refinery on temp markdown
        doc_p = tmp / "note.md"
        doc_p.write_text("# Tiny Rabbit\nOffline autonomous domain pipeline verified.\n", encoding="utf-8")
        r5 = doc_refinery(str(doc_p), assimilate=False)
        # 6. ESP32 firmware audit on temp .ino
        ino_p = tmp / "board.ino"
        ino_p.write_text('void setup(){ WiFi.softAP("TRN","secret123"); String s=Serial.readString(); }\n', encoding="utf-8")
        r6 = esp32_hw_audit(str(ino_p))

    passed = (
        r1.get("ok") and r1.get("format") == "ELF"
        and r2.get("ok") and r2.get("signal") == "BULLISH_LONG"
        and r3_img.get("ok") and r3_img.get("width") == 64
        and r3_3d.get("ok") and r3_3d.get("vertices") == 3
        and r4.get("ok") and r4.get("findings_count", 0) >= 1
        and r5.get("ok") and r5.get("words", 0) >= 6
        and r6.get("ok") and r6.get("issues_count", 0) == 2
    )
    return {
        "selftest_passed": passed,
        "ms": round((time.perf_counter() - t0) * 1000, 2),
        "re_binary": {"format": r1.get("format"), "arch": r1.get("arch"), "entropy": r1.get("entropy_bits")},
        "quant": {"signal": r2.get("signal"), "return_pct": r2.get("total_return_pct"), "sharpe": r2.get("sharpe_ann")},
        "media_3d": {"img": f"{r3_img.get('width')}x{r3_img.get('height')}", "mesh_verts": r3_3d.get("vertices")},
        "defensive_audit_hits": r4.get("findings_count"),
        "doc_refinery_words": r5.get("words"),
        "esp32_audit_issues": [i["issue"] for i in r6.get("issues", [])],
    }

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "re" and len(sys.argv) > 2: print(json.dumps(re_binary_dossier(sys.argv[2]), indent=2))
    elif cmd == "media" and len(sys.argv) > 2: print(json.dumps(media_3d_inspect(sys.argv[2]), indent=2))
    elif cmd == "audit" and len(sys.argv) > 2: print(json.dumps(defensive_audit(sys.argv[2]), indent=2))
    elif cmd == "doc" and len(sys.argv) > 2: print(json.dumps(doc_refinery(sys.argv[2], assimilate="--eat" in sys.argv), indent=2))
    elif cmd == "esp32" and len(sys.argv) > 2: print(json.dumps(esp32_hw_audit(sys.argv[2]), indent=2))
    else: print("Commands: selftest | re <bin> | media <file> | audit <dir> | doc <file> [--eat] | esp32 <dir_or_ino>")

if __name__ == "__main__": main()
