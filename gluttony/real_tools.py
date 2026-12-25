#!/usr/bin/env python3
"""GLUTTONY Real Heavy Tools & Libraries Registry (v2 — 100% live-verified)."""
import importlib.metadata, json, shutil, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT_MAP = ROOT / "gluttony" / "real_tools_map.json"

BINARIES = {
    "reverse_eng": ["r2","rabin2","rahash2","rasm2","radiff2","rafind2","ragg2","rarun2","rax2","objdump","readelf","strings","nm","strip","size","addr2line","ar","c++filt","gdb","strace","patchelf","xxd","file","hexdump","od","hexedit","yara"],
    "security_net": ["nmap","openssl","exiftool","dig","nslookup","host","whois","nc","curl","wget","ssh","scp","sftp","ssh-keygen","gpg","socat","age","aria2c","rsync","ping","ip","ss"],
    "media_game_docs": ["ffmpeg","ffprobe","sox","play","rec","magick","convert","identify","mogrify","dot","mediainfo","yt-dlp","tesseract","pdftotext","pdfinfo","pdftoppm","pdfimages","pandoc","espeak","qrencode"],
    "dev_data_hw": ["sqlite3","jq","rg","fd","fzf","bat","tree","htop","tmux","zip","unzip","7z","zstd","lz4","gzip","bzip2","xz","tar","gh","git","clang","clang++","gcc","g++","cmake","make","ninja","pkg-config","node","npm","npx","python3","pip","bc","awk","sed","diff","patch","dos2unix","esptool.py","esptool"],
}

def scan() -> dict:
    found_bins, missing_bins = {}, []
    for cat, names in BINARIES.items():
        for b in names:
            p = shutil.which(b)
            if p: found_bins[b] = {"type": "binary", "category": cat, "path": p}
            else: missing_bins.append(b)
    py_pkgs = {}
    for dist in importlib.metadata.distributions():
        name = (dist.metadata.get("Name") or "").strip()
        if name: py_pkgs[name.lower()] = {"type": "python_pkg", "version": dist.version}
    reg = {"installed_binaries_count": len(found_bins), "installed_py_pkgs_count": len(py_pkgs),
           "total_real_heavy_tools": len(found_bins) + len(py_pkgs),
           "binaries": found_bins, "python_pkgs": dict(sorted(py_pkgs.items())),
           "missing_binaries": missing_bins}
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
                          "missing_binaries_count": len(reg["missing_binaries"])}, indent=2))
    elif cmd == "list":
        reg = scan()
        print(f"BINARIES ({reg['installed_binaries_count']}):", ", ".join(sorted(reg["binaries"])))
        print(f"PY_PKGS ({reg['installed_py_pkgs_count']}):", ", ".join(sorted(reg["python_pkgs"])))
    elif cmd == "run":
        if len(sys.argv) < 3: print("Usage: real_tools.py run <bin> [args...]"); sys.exit(1)
        print(json.dumps(run_bin(sys.argv[2], sys.argv[3:]), indent=2))

if __name__ == "__main__":
    main()
