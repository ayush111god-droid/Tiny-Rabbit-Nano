#!/usr/bin/env python3
"""SUDARSHAN CHAKRA — Phase 1 Core Fortress (Mudra + Visha-Kanya + Dvarapala + Chitragupta)"""
import hashlib, hmac, ipaddress, json, os, re, secrets, sys, time, urllib.parse, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VAULT = ROOT / "vault" / "sudarshan"
SNAP_DIR = VAULT / "snapshots"
KEY_FILE = VAULT / ".seal_key"
MANIFEST = VAULT / "manifest.json"
CANARY = VAULT / ".canary.tmag"
LEDGER = VAULT / "audit_chain.jsonl"

CORE_FILES = [
    "tiny_rabbit.py", "sudarshan/chakra.py", "gluttony/gluttony.py",
    "gluttony/harvester.py", "gluttony/tool_hub.py", "gluttony/real_tools.py",
    "gluttony/organs/organ_map.json",
]

DLP_PATTERNS = [
    ("aws_access_key", r"AKIA[0-9A-Z]{16}"),
    ("github_token", r"gh[pousr]_[A-Za-z0-9]{20,}"),
    ("google_api_key", r"AIza[0-9A-Za-z\-_]{30,}"),
    ("slack_token", r"xox[baprs]-[0-9A-Za-z-]{10,}"),
    ("private_key", r"-----BEGIN (?:RSA |EC |OPENSSH |DSA )?PRIVATE KEY-----"),
    ("jwt_token", r"eyJ[A-Za-z0-9_-]{10,}\.eyJ[A-Za-z0-9_-]{10,}\.[A-Za-z0-9_-]{10,}"),
]

def _ensure_dirs(): SNAP_DIR.mkdir(parents=True, exist_ok=True)
def _sha256_bytes(d: bytes) -> str: return hashlib.sha256(d).hexdigest()
def _hmac_hex(k: bytes, d: bytes) -> str: return hmac.new(k, d, hashlib.sha256).hexdigest()

def _get_key() -> bytes:
    _ensure_dirs()
    if not KEY_FILE.exists():
        KEY_FILE.write_bytes(secrets.token_bytes(32))
        try: os.chmod(KEY_FILE, 0o600)
        except OSError: pass
    return KEY_FILE.read_bytes()

def _atomic_write(path: Path, data: bytes):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_bytes(data); os.replace(tmp, path)

def audit_log(event: str, detail: dict) -> dict:
    _ensure_dirs()
    prev = "0" * 64
    if LEDGER.exists():
        lines = [ln for ln in LEDGER.read_text(encoding="utf-8").splitlines() if ln.strip()]
        if lines: prev = json.loads(lines[-1]).get("hash", prev)
    rec = {"ts": int(time.time()), "event": event, "detail": detail, "prev": prev}
    rec["hash"] = _sha256_bytes(json.dumps(rec, sort_keys=True, separators=(",", ":")).encode("utf-8"))
    with LEDGER.open("a", encoding="utf-8") as f:
        f.write(json.dumps(rec, sort_keys=True) + "\n")
    return rec

def verify_chain() -> dict:
    if not LEDGER.exists(): return {"ok": True, "entries": 0}
    prev = "0" * 64
    lines = [ln for ln in LEDGER.read_text(encoding="utf-8").splitlines() if ln.strip()]
    for idx, ln in enumerate(lines):
        rec = json.loads(ln); stored = rec.pop("hash", "")
        if rec.get("prev") != prev: return {"ok": False, "broken_at": idx, "reason": "prev_mismatch"}
        exp = _sha256_bytes(json.dumps(rec, sort_keys=True, separators=(",", ":")).encode("utf-8"))
        if not hmac.compare_digest(stored, exp): return {"ok": False, "broken_at": idx, "reason": "hash_tampered"}
        prev = stored
    return {"ok": True, "entries": len(lines)}

def scan_dlp(text: str) -> list:
    return [name for name, pat in DLP_PATTERNS if re.search(pat, text)]

def check_url(url: str) -> dict:
    u = urllib.parse.urlparse(url.strip())
    if u.scheme not in ("http", "https"): return {"allowed": False, "reason": f"blocked_scheme:{u.scheme or 'none'}"}
    host = (u.hostname or "").lower()
    if not host or host in ("localhost", "127.0.0.1", "0.0.0.0", "::1"): return {"allowed": False, "reason": f"blocked_host:{host}"}
    try:
        ip = ipaddress.ip_address(host)
        if ip.is_private or ip.is_loopback or ip.is_link_local or ip.is_multicast or ip.is_reserved:
            return {"allowed": False, "reason": f"blocked_ip:{host}"}
    except ValueError: pass
    return {"allowed": True, "host": host}

def _canary_payload(key: bytes) -> bytes:
    body = b"TR_SUDARSHAN_CANARY_V1_DO_NOT_MODIFY:"
    return body + _hmac_hex(key, body).encode("ascii")

def seal() -> dict:
    key, entries = _get_key(), {}
    for rel in CORE_FILES:
        p = ROOT / rel
        if not p.exists(): continue
        raw = p.read_bytes(); snap = rel.replace("/", "__") + ".zsnap"
        _atomic_write(SNAP_DIR / snap, zlib.compress(raw, level=6))
        entries[rel] = {"sha256": _sha256_bytes(raw), "bytes": len(raw), "snap": snap}
    cb = _canary_payload(key); _atomic_write(CANARY, cb)
    body = {"version": 1, "ts": int(time.time()), "canary_sha256": _sha256_bytes(cb), "files": entries}
    sig = _hmac_hex(key, json.dumps(body, sort_keys=True, separators=(",", ":")).encode("utf-8"))
    _atomic_write(MANIFEST, json.dumps({"body": body, "hmac": sig}, indent=2).encode("utf-8"))
    audit_log("SEAL", {"files": len(entries)})
    return {"status": "SEALED", "files_sealed": len(entries), "canary": "ARMED"}

def verify() -> dict:
    if not MANIFEST.exists(): return {"ok": False, "error": "MANIFEST_MISSING"}
    key, m = _get_key(), json.loads(MANIFEST.read_text(encoding="utf-8"))
    body = m.get("body", {})
    exp_sig = _hmac_hex(key, json.dumps(body, sort_keys=True, separators=(",", ":")).encode("utf-8"))
    m_ok = hmac.compare_digest(m.get("hmac", ""), exp_sig)
    c_ok = CANARY.exists() and hmac.compare_digest(_sha256_bytes(CANARY.read_bytes()), body.get("canary_sha256", ""))
    tampered, missing = [], []
    for rel, meta in body.get("files", {}).items():
        p = ROOT / rel
        if not p.exists(): missing.append(rel)
        elif not hmac.compare_digest(_sha256_bytes(p.read_bytes()), meta["sha256"]): tampered.append(rel)
    ch = verify_chain()
    ok = m_ok and c_ok and not tampered and not missing and ch["ok"]
    if not ok: audit_log("BREACH_DETECTED", {"manifest_ok": m_ok, "canary_ok": c_ok, "tampered": tampered, "missing": missing, "chain_ok": ch["ok"]})
    return {"ok": ok, "manifest_ok": m_ok, "canary_ok": c_ok, "tampered": tampered, "missing": missing, "chain": ch}

def heal() -> dict:
    v = verify()
    if v["ok"]: return {"status": "HEALTHY", "healed": []}
    key, body = _get_key(), json.loads(MANIFEST.read_text(encoding="utf-8"))["body"]
    healed, failed = [], []
    for rel in v["tampered"] + v["missing"]:
        snap = SNAP_DIR / body["files"][rel]["snap"]
        if not snap.exists(): failed.append(rel); continue
        raw = zlib.decompress(snap.read_bytes())
        if not hmac.compare_digest(_sha256_bytes(raw), body["files"][rel]["sha256"]): failed.append(rel); continue
        _atomic_write(ROOT / rel, raw); healed.append(rel)
    if not v["canary_ok"]:
        _atomic_write(CANARY, _canary_payload(key)); healed.append(".canary.tmag")
    audit_log("HEAL_COMPLETE", {"healed": healed, "failed": failed})
    return {"status": "HEALED" if not failed else "PARTIAL", "healed": healed, "failed": failed}

def selftest() -> dict:
    r_seal = seal()
    dlp_aws, dlp_clean = scan_dlp("token=AKIAIOSFODNN7EXAMPLE"), scan_dlp("hello tiny rabbit nano")
    u_file, u_ssrf, u_priv, u_ok = check_url("file:///etc/passwd"), check_url("http://127.0.0.1:8080"), check_url("http://192.168.4.1/"), check_url("https://github.com/ayush111god-droid")
    target = ROOT / "tiny_rabbit.py"; orig_sha = _sha256_bytes(target.read_bytes())
    target.write_text("# CORRUPTED_BY_ATTACKER\n", encoding="utf-8"); CANARY.write_bytes(b"TAMPERED_CANARY")
    v_bad, h_res, v_good = verify(), heal(), verify()
    passed = (r_seal["status"]=="SEALED" and "aws_access_key" in dlp_aws and dlp_clean==[]
              and not u_file["allowed"] and not u_ssrf["allowed"] and not u_priv["allowed"] and u_ok["allowed"]
              and not v_bad["ok"] and "tiny_rabbit.py" in v_bad["tampered"] and not v_bad["canary_ok"]
              and h_res["status"]=="HEALED" and v_good["ok"] and _sha256_bytes(target.read_bytes())==orig_sha)
    return {"selftest_passed": passed, "sealed_files": r_seal["files_sealed"], "dlp_blocked": dlp_aws,
            "ssrf_blocked": [u_file["reason"], u_ssrf["reason"], u_priv["reason"]],
            "tamper_detected": v_bad["tampered"], "healed": h_res["healed"], "chain_entries": v_good["chain"]["entries"]}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "verify"
    if cmd == "seal": print(json.dumps(seal(), indent=2))
    elif cmd == "verify": print(json.dumps(verify(), indent=2))
    elif cmd == "heal": print(json.dumps(heal(), indent=2))
    elif cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "dlp": print(json.dumps({"hits": scan_dlp(" ".join(sys.argv[2:]))}, indent=2))
    elif cmd == "url": print(json.dumps(check_url(sys.argv[2] if len(sys.argv) > 2 else ""), indent=2))
    else: print("Commands: seal | verify | heal | selftest | dlp <text> | url <url>")

if __name__ == "__main__": main()
