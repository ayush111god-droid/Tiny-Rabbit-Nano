#!/usr/bin/env python3
"""GLUTTONY — Phase 4: Universal Multi-Modal Consumer (Code, Repos, PDFs, ELF, GGUF, URLs)"""
import ast, hashlib, json, re, struct, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra, dvarapala

OUT_DIR = ROOT / "vault" / "consumed"
ATOMS_FILE = OUT_DIR / "atoms.jsonl"
INDEX_FILE = OUT_DIR / "seen_sha256.json"
CODE_EXTS = {".py",".cpp",".hpp",".c",".h",".ino",".js",".ts",".rs",".go",".sh",".md",".txt",".json",".yaml",".yml"}
SKIP_DIRS = {".git","__pycache__","node_modules","build","snapshots","quarantine"}

def _load_seen() -> set:
    if INDEX_FILE.exists():
        try: return set(json.loads(INDEX_FILE.read_text(encoding="utf-8")))
        except Exception: pass
    return set()

def _save_seen(seen: set):
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    INDEX_FILE.write_text(json.dumps(sorted(seen)), encoding="utf-8")

def _emit_atom(kind: str, source: str, content: str, meta: dict, seen: set) -> bool:
    if not content.strip(): return False
    if chakra.scan_dlp(content):
        chakra.audit_log("CONSUMER_DLP_SKIP", {"source": source[:120]}); return False
    sha = hashlib.sha256(f"{kind}:{content}".encode("utf-8")).hexdigest()
    if sha in seen: return False
    seen.add(sha); OUT_DIR.mkdir(parents=True, exist_ok=True)
    rec = {"sha": sha[:16], "ts": int(time.time()), "kind": kind, "source": source, "meta": meta, "content": content[:4000]}
    with ATOMS_FILE.open("a", encoding="utf-8") as f:
        f.write(json.dumps(rec, ensure_ascii=False) + "\n")
    return True

def _parse_gguf_header(path: Path) -> dict:
    with path.open("rb") as f: head = f.read(24)
    if len(head) < 24 or head[:4] != b"GGUF": return {"valid": False}
    ver, nt, nkv = struct.unpack("<IQQ", head[4:24])
    return {"valid": True, "format": "GGUF", "version": ver, "tensors": nt, "kv_pairs": nkv, "mb": round(path.stat().st_size/(1024*1024), 2)}

def consume_code_file(path: Path, seen: set) -> dict:
    txt = path.read_text(encoding="utf-8", errors="ignore")
    if chakra.scan_dlp(txt): return {"added": 0, "skipped_dlp": 1}
    added = 0
    if path.suffix == ".py":
        try:
            tree = ast.parse(txt)
            fns = [n.name for n in tree.body if isinstance(n, ast.FunctionDef)]
            clss = [n.name for n in tree.body if isinstance(n, ast.ClassDef)]
            imps = []
            for n in tree.body:
                if isinstance(n, ast.Import): imps.extend(a.name for a in n.names)
                elif isinstance(n, ast.ImportFrom) and n.module: imps.append(n.module)
            s = f"Python module {path.name}: functions={fns[:25]} classes={clss[:15]} imports={sorted(set(imps))[:20]}"
            if _emit_atom("code_ast", str(path), s, {"ext":".py","lines":len(txt.splitlines()),"fn_count":len(fns)}, seen): added += 1
        except SyntaxError: pass
    for i in range(0, min(len(txt), 24000), 2000):
        ch = txt[i:i+2000].strip()
        if len(ch) >= 40 and _emit_atom("code_chunk", f"{path}#{i}", ch, {"ext": path.suffix}, seen): added += 1
    return {"added": added, "skipped_dlp": 0}

def consume_binary_file(path: Path, seen: set) -> dict:
    head = path.read_bytes()[:64]
    meta = {"bytes": path.stat().st_size}
    if head[:4] == b"GGUF":
        meta.update(_parse_gguf_header(path))
        s = f"GGUF model {path.name}: v{meta['version']} tensors={meta['tensors']} kv={meta['kv_pairs']} size={meta['mb']}MB"
        return {"added": 1 if _emit_atom("model_gguf", str(path), s, meta, seen) else 0, "skipped_dlp": 0}
    if head[:4] == b"\x7fELF":
        meta["format"] = "ELF"
        meta["file_info"] = dvarapala.safe_run_bin("file", [str(path)]).get("stdout","").strip()[:200]
        sample = " | ".join(dvarapala.safe_run_bin("strings", ["-n","6",str(path)]).get("stdout","").splitlines()[:20])
        s = f"ELF binary {path.name}: {meta['file_info']} | strings: {sample}"
        return {"added": 1 if _emit_atom("binary_elf", str(path), s, meta, seen) else 0, "skipped_dlp": 0}
    return {"added": 0, "skipped_dlp": 0}

def consume_pdf_file(path: Path, seen: set) -> dict:
    text = ""
    try:
        from pypdf import PdfReader
        text = "\n".join((pg.extract_text() or "") for pg in PdfReader(str(path)).pages[:30])
    except Exception:
        r = dvarapala.safe_run_bin("pdftotext", [str(path), "-"])
        if r.get("ok"): text = r.get("stdout","")
    added = 0
    for i in range(0, min(len(text), 30000), 2000):
        ch = text[i:i+2000].strip()
        if len(ch) >= 40 and _emit_atom("pdf_text", f"{path}#{i}", ch, {"ext":".pdf"}, seen): added += 1
    return {"added": added, "skipped_dlp": 0}

def consume_url(url: str, seen: set) -> dict:
    r = dvarapala.safe_fetch(url)
    if not r.get("ok"): return {"added": 0, "blocked": True, "reason": r.get("reason")}
    raw = r["text"]
    try:
        from bs4 import BeautifulSoup
        text = BeautifulSoup(raw, "html.parser").get_text(" ", strip=True)
    except Exception: text = re.sub(r"<[^>]+>", " ", raw)
    text = re.sub(r"\s+", " ", text).strip()
    added = 0
    for i in range(0, min(len(text), 20000), 2000):
        ch = text[i:i+2000].strip()
        if len(ch) >= 40 and _emit_atom("web_text", f"{url}#{i}", ch, {"url": url}, seen): added += 1
    return {"added": added, "blocked": False}

def consume(target: str) -> dict:
    seen, t0 = _load_seen(), time.perf_counter()
    if target.startswith(("http://","https://","file://")):
        res = consume_url(target, seen); _save_seen(seen)
        return {"target": target, "ms": round((time.perf_counter()-t0)*1000, 2), **res, "total_atoms": len(seen)}
    p = Path(target).expanduser()
    if not p.exists(): return {"error": f"not_found:{target}"}
    files = [p] if p.is_file() else [f for f in p.rglob("*") if f.is_file() and not any(s in f.parts for s in SKIP_DIRS)]
    total_added, dlp_skipped, scanned = 0, 0, 0
    for f in files[:200]:
        scanned += 1; ext = f.suffix.lower()
        if ext == ".pdf": r = consume_pdf_file(f, seen)
        elif ext in CODE_EXTS: r = consume_code_file(f, seen)
        elif ext in (".gguf",".bin",".so",".elf",".exe",".dll",""): r = consume_binary_file(f, seen)
        else: continue
        total_added += r.get("added", 0); dlp_skipped += r.get("skipped_dlp", 0)
    _save_seen(seen)
    chakra.audit_log("GLUTTONY_CONSUME", {"target": str(p), "scanned": scanned, "added": total_added, "dlp_skipped": dlp_skipped})
    return {"target": str(p), "files_scanned": scanned, "atoms_added": total_added, "dlp_skipped": dlp_skipped,
            "total_atoms": len(seen), "ms": round((time.perf_counter()-t0)*1000, 2)}

def selftest() -> dict:
    r1 = consume(str(ROOT / "sudarshan"))
    r2 = consume("file:///etc/passwd")
    r3 = consume(str(ROOT / "sudarshan"))
    passed = r1.get("atoms_added", 0) > 0 and r2.get("blocked") is True and r3.get("atoms_added") == 0
    return {"selftest_passed": passed, "first_pass_added": r1.get("atoms_added"), "dedup_second_pass": r3.get("atoms_added"),
            "blocked_file_url": r2.get("reason"), "total_atoms": r3.get("total_atoms")}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "eat" and len(sys.argv) >= 3: print(json.dumps(consume(sys.argv[2]), indent=2))
    else: print("Commands: selftest | eat <file|folder|gguf|pdf|url>")

if __name__ == "__main__": main()
