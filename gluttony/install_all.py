#!/usr/bin/env python3
"""One-Click Installer: runs all gluttony tool packs + prints total."""
import json, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
G = ROOT / "gluttony"
scripts = [p for p in [G / "install_200_tools.py", *sorted(G.glob("pack_part*.py"))] if p.exists()]
ran = []
for s in scripts:
    r = subprocess.run([sys.executable, str(s)], cwd=str(ROOT), capture_output=True, text=True)
    ran.append({"script": s.name, "ok": r.returncode == 0})
    if r.returncode != 0:
        print(f"FAIL {s.name}: {r.stderr or r.stdout}"); sys.exit(1)
omap = json.loads((G / "organs" / "organ_map.json").read_text(encoding="utf-8"))
cats = {}
for v in omap.values():
    c = v.get("category", "assimilated"); cats[c] = cats.get(c, 0) + 1
print(json.dumps({"ran_packs": ran, "total_tools": len(omap), "categories": cats}, indent=2))
