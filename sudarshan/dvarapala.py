#!/usr/bin/env python3
"""SUDARSHAN CHAKRA — Phase 3: Dvarapala Zero-Trust Execution, Sandbox & Network Shield"""
import ast, json, os, resource, shutil, subprocess, sys, urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "sudarshan"))
sys.path.insert(0, str(ROOT / "gluttony"))
import chakra, real_tools

DENIED_BINS = {"sh","bash","zsh","dash","rm","rmdir","dd","mkfs","chmod","chown","kill","pkill","su","sudo"}
DANGEROUS_ARG_SUBSTR = ("--no-preserve-root","/dev/block","/dev/sd","of=/dev/","$(","`")
BLOCKED_MODS = {"os","sys","subprocess","socket","ctypes","shutil","pathlib","urllib","http","importlib","builtins","signal","pty","fcntl","mmap","pickle","marshal","multiprocessing","threading"}
BLOCKED_CALLS = {"eval","exec","compile","open","__import__","getattr","setattr","delattr","globals","locals","vars","breakpoint","input"}

def _allowed_bins() -> set:
    mp = ROOT / "gluttony" / "real_tools_map.json"
    reg = json.loads(mp.read_text(encoding="utf-8")) if mp.exists() else real_tools.scan()
    return set(reg.get("binaries", {}).keys()) - DENIED_BINS

def safe_run_bin(name: str, args: list, timeout: int = 30) -> dict:
    if name in DENIED_BINS or name not in _allowed_bins():
        chakra.audit_log("DVARAPALA_BIN_BLOCK", {"bin": name, "reason": "not_allowlisted"})
        return {"ok": False, "blocked": True, "reason": f"binary_not_allowed:{name}"}
    for a in args:
        sa = str(a)
        if sa in ("-rf","-fr","/") or any(b in sa for b in DANGEROUS_ARG_SUBSTR):
            chakra.audit_log("DVARAPALA_ARG_BLOCK", {"bin": name, "arg": sa[:80]})
            return {"ok": False, "blocked": True, "reason": f"dangerous_arg:{sa[:40]}"}
    p = shutil.which(name)
    if not p: return {"ok": False, "reason": f"not_found:{name}"}
    def _bin_lim():
        try: resource.setrlimit(resource.RLIMIT_CPU, (15, 15))
        except Exception: pass
    try:
        r = subprocess.run([p, *[str(a) for a in args]], shell=False, capture_output=True, text=True, timeout=timeout, preexec_fn=_bin_lim)
        return {"ok": r.returncode==0, "rc": r.returncode, "bin": p, "stdout": r.stdout[:8192], "stderr": r.stderr[:2048]}
    except subprocess.TimeoutExpired:
        return {"ok": False, "reason": "timeout"}

def ast_audit(code: str) -> dict:
    try: tree = ast.parse(code)
    except SyntaxError as e: return {"safe": False, "reason": f"syntax_error:{e.msg}"}
    for n in ast.walk(tree):
        if isinstance(n, ast.Import):
            for a in n.names:
                if a.name.split(".")[0] in BLOCKED_MODS: return {"safe": False, "reason": f"blocked_import:{a.name}"}
        elif isinstance(n, ast.ImportFrom):
            if (n.module or "").split(".")[0] in BLOCKED_MODS: return {"safe": False, "reason": f"blocked_import:{n.module}"}
        elif isinstance(n, ast.Attribute) and n.attr.startswith("__"): return {"safe": False, "reason": f"blocked_dunder:{n.attr}"}
        elif isinstance(n, ast.Name) and n.id.startswith("__"): return {"safe": False, "reason": f"blocked_dunder:{n.id}"}
        elif isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id in BLOCKED_CALLS:
            return {"safe": False, "reason": f"blocked_call:{n.func.id}"}
        elif isinstance(n, ast.BinOp) and isinstance(n.op, ast.Pow):
            if isinstance(n.right, ast.Constant) and isinstance(n.right.value, (int, float)) and abs(n.right.value) > 100:
                return {"safe": False, "reason": "exponent_dos"}
    return {"safe": True}

def safe_exec_python(code: str, test_expr: str = "") -> dict:
    chk = ast_audit(code)
    if not chk["safe"]: chakra.audit_log("DVARAPALA_PY_BLOCK", chk); return {"ok": False, "blocked": True, **chk}
    if test_expr:
        tchk = ast_audit(test_expr)
        if not tchk["safe"]: return {"ok": False, "blocked": True, **tchk}
    runner = code + "\n" + (f"assert bool({test_expr}), 'TEST_FAILED'\nprint('SANDBOX_PASS')\n" if test_expr else "print('SANDBOX_PASS')\n")
    def _py_lim():
        try: resource.setrlimit(resource.RLIMIT_CPU, (3, 3))
        except Exception: pass
    safe_env = {k: os.environ[k] for k in ("LD_LIBRARY_PATH","PREFIX","ANDROID_ROOT","ANDROID_DATA") if k in os.environ}
    try:
        r = subprocess.run([sys.executable, "-I", "-c", runner], env=safe_env, capture_output=True, text=True, timeout=5, preexec_fn=_py_lim)
        return {"ok": r.returncode==0 and "SANDBOX_PASS" in r.stdout, "stdout": r.stdout.strip()[:1000], "stderr": r.stderr.strip()[:500]}
    except subprocess.TimeoutExpired:
        return {"ok": False, "reason": "sandbox_timeout"}

def safe_fetch(url: str, max_bytes: int = 1048576, timeout: int = 12) -> dict:
    u_chk = chakra.check_url(url)
    if not u_chk["allowed"]:
        chakra.audit_log("DVARAPALA_URL_BLOCK", {"url": url[:120], "reason": u_chk["reason"]})
        return {"ok": False, "blocked": True, "reason": u_chk["reason"]}
    req = urllib.request.Request(url, headers={"User-Agent": "TinyRabbitNano/3.4"})
    with urllib.request.urlopen(req, timeout=timeout) as resp: raw = resp.read(max_bytes + 1)
    text = raw[:max_bytes].decode("utf-8", errors="ignore")
    hits = chakra.scan_dlp(text)
    if hits:
        chakra.audit_log("DVARAPALA_DLP_FETCH", {"url": url[:120], "hits": hits})
        return {"ok": False, "blocked": True, "reason": "dlp_secret_detected", "hits": hits}
    return {"ok": True, "bytes": len(raw[:max_bytes]), "truncated": len(raw) > max_bytes, "text": text}

def selftest() -> dict:
    b1, b2 = safe_run_bin("rm", ["-rf", "/"]), safe_run_bin("python3", ["--version"])
    p1 = safe_exec_python("import os\nos.system('id')")
    p2 = safe_exec_python("x = ().__class__.__bases__")
    p3 = safe_exec_python("x = 2 ** 999999")
    p4 = safe_exec_python("def sq(n): return n * n", "sq(9) == 81")
    f1, f2 = safe_fetch("file:///etc/passwd"), safe_fetch("http://127.0.0.1:8080/secret")
    passed = (b1.get("blocked") and b2.get("ok") and p1.get("blocked") and p2.get("blocked")
              and p3.get("blocked") and p4.get("ok") and f1.get("blocked") and f2.get("blocked"))
    return {"selftest_passed": passed, "bin_blocked_rm": b1.get("reason"), "bin_allowed_py": b2.get("stdout","").strip(),
            "py_blocked": [p1.get("reason"), p2.get("reason"), p3.get("reason")],
            "py_sandbox_pass": p4.get("ok"), "fetch_blocked": [f1.get("reason"), f2.get("reason")]}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "bin" and len(sys.argv) >= 3: print(json.dumps(safe_run_bin(sys.argv[2], sys.argv[3:]), indent=2))
    elif cmd == "fetch" and len(sys.argv) >= 3:
        r = safe_fetch(sys.argv[2]); print(json.dumps({k: v for k, v in r.items() if k != "text"}, indent=2))
    else: print("Commands: selftest | bin <name> [args...] | fetch <url>")

if __name__ == "__main__": main()
