#!/usr/bin/env python3
"""Safe Termux pip installer: 1-by-1, pre-built wheels only (zero C/Rust compile errors)."""
import subprocess, sys

PKGS = [
    # Trading / Crypto / Finance
    "pycoingecko", "ta", "numpy-financial",
    # Reverse Eng / Binary / Hardware
    "pyelftools", "pefile", "esptool", "pyserial", "construct", "hexdump", "bitstring",
    # Game / 3D / Audio / Video / Graphics
    "trimesh", "pydub", "mutagen", "imageio", "opensimplex", "mido", "yt-dlp", "qrcode", "svgwrite", "fonttools",
    # Security / Net / Web
    "pyjwt", "pyotp", "dnspython", "python-whois", "tldextract", "httpx", "websockets",
    "requests", "beautifulsoup4", "feedparser", "soupsieve", "urllib3", "certifi", "charset-normalizer",
    # Docs / PDF / Office / Data / Config
    "pypdf", "reportlab", "openpyxl", "python-docx", "python-pptx", "markdown",
    "pyyaml", "toml", "tomli", "tabulate", "jinja2", "fpdf2", "xlsxwriter", "defusedxml",
    # AI / Math / Graph / CLI / Automation
    "sympy", "mpmath", "networkx", "rich", "typer", "click", "tqdm", "loguru",
    "schedule", "diskcache", "tinydb", "faker", "dateparser", "arrow", "pint", "colorama", "pygments", "packaging",
]

ok, skip = [], []
for p in PKGS:
    r = subprocess.run(
        [sys.executable, "-m", "pip", "install", "--quiet", "--only-binary=:all:", p],
        capture_output=True, text=True
    )
    if r.returncode == 0:
        ok.append(p)
        print(f"OK   : {p}")
    else:
        skip.append(p)
        print(f"SKIP : {p}")

print(f"\nDONE -> Installed/Ready: {len(ok)} | Skipped (no wheel): {len(skip)}")
if skip:
    print("Skipped list:", ", ".join(skip))
