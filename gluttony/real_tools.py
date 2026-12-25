#!/usr/bin/env python3
"""GLUTTONY Real Heavy Tools Registry & Runner (only genuinely installed binaries & libs)."""
import importlib.util, json, shutil, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT_MAP = ROOT / "gluttony" / "real_tools_map.json"

BINARIES = {
    "reverse_eng": ["r2","rabin2","rahash2","rasm2","objdump","readelf","strings","nm","strip","size","gdb","strace","patchelf","xxd","file"],
    "security_net": ["nmap","openssl","exiftool","dig","nslookup","whois","nc","curl","wget","ssh","gpg","socat","age"],
    "media_game": ["ffmpeg","ffprobe","sox","magick","convert","dot","mediainfo","yt-dlp"],
    "dev_data": ["sqlite3","jq","rg","fd","fzf","bat","tree","htop","tmux","zip","unzip","7z","zstd","lz4","gh","git","clang","clang++","cmake","make","ninja","node","npm","python3"],
}
PY_PKGS = {
    "trading_quant": ["yfinance","ta","ccxt","numpy","sympy"],
    "reverse_eng_py": ["elftools","pefile"],
    "media_game_py": ["PIL","trimesh","pydub"],
    "security_web_py": ["cryptography","requests","bs4","rich"],
}

def scan() -> dict:
    found_bins, missing_bins = {}, []
    for cat, names in BINARIES.items():
        for b in names:
            p = shutil.which(b)
            if p: found_bins[b] = {"type": "binary", "category": cat, "path": p}
            else: missing_bins.append(b)
    found_py, missing_py = {}, []
    for cat, mods in PY_PKGS.items():
        for m in mods:
            sp = importlib.util.find_spec(m)
            if sp is not None: found_py[m] = {"type": "python_pkg", "category": cat, "origin": str(sp.origin)}
            else: missing_py.append(m)
    reg = {"installed_binaries_count": len(found_bins), "installed_py_pkgs_count": len(found_py),
           "total_real_heavy_tools": len(found_bins) + len(found_py),
           "binaries": found_bins, "python_pkgs": found_py,
           "missing_binaries": missing_bins, "missing_py_pkgs": missing_py}
    OUT_MAP.write_text(json.dumps(reg, indent=2), encoding="utf-8")
    return reg

def run_bin(name: str, args: list) -> dict:
    p = shutil.which(name)
    if not p: return {"ok": False, "error": f"Binary '{name}' not installed."}
    r = subprocess.run([p, *args], capture_output=True, text=True, timeout=60)
    return {"ok": r.returncode == 0, "rc": r.returncode, "bin": p, "stdout": r.stdout[:4000], "stderr": r.stderr[:1000]}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "scan"
    if cmd == "scan":
        reg = scan()
        print(json.dumps({"installed_binaries": reg["installed_binaries_count"],
                          "installed_py_pkgs": reg["installed_py_pkgs_count"],
                          "total_real_heavy_tools": reg["total_real_heavy_tools"],
                          "missing_binaries": reg["missing_binaries"],
                          "missing_py_pkgs": reg["missing_py_pkgs"]}, indent=2))
    elif cmd == "list":
        reg = scan()
        print("BINARIES:", ", ".join(sorted(reg["binaries"])))
        print("PY_PKGS:", ", ".join(sorted(reg["python_pkgs"])))
    elif cmd == "run":
        if len(sys.argv) < 3: print("Usage: real_tools.py run <bin> [args...]"); sys.exit(1)
        print(json.dumps(run_bin(sys.argv[2], sys.argv[3:]), indent=2))

if __name__ == "__main__":
    main()
