#!/usr/bin/env python3
import json, os, sys
sys.path.insert(0, "tools")
from init_domains import DOMAINS

p = fail = 0
def chk(c, name):
    global p, fail
    if c: p += 1
    else: fail += 1; print(f"[FAIL] {name}")

chk(len(DOMAINS) == 30, "01. Exactly 30 domains defined")

total_parts = 0
all_ok = True
for idx, (slug, _, _) in enumerate(DOMAINS, 1):
    mp = f"domains/{slug}/manifest.json"
    if not os.path.exists(mp):
        all_ok = False; break
    d = json.load(open(mp))
    if len(d["parts"]) != 60 or d["domain_index"] != idx:
        all_ok = False; break
    total_parts += len(d["parts"])

chk(all_ok and total_parts == 1800, "02. All 30 domain folders exist with 60 parts each (1,800)")

mag = json.load(open("domains/13_mag_personal_memory/manifest.json"))
chk(mag["domain_index"] == 13 and len(mag["parts"]) == 60, "03. Domain 13 MAG Personal Memory has 60 parts")

d01 = json.load(open("domains/01_core_architecture/manifest.json"))
chk(d01["parts"][0]["part_id"] == "D01P01" and d01["parts"][59]["part_id"] == "D01P60", "04. Domain 01 IDs D01P01..D01P60 valid")

ref = json.load(open("refinery/link_manifest.json"))
chk(sum(ref["chambers"].values()) == 1800 and len(ref["linked_domains"]) == 30, "05. Layer-2 Ancient Refinery sums to 1,800 & links all 30 domains")

chk(os.path.isdir("domains/01_core_architecture/parts") and os.path.isdir("domains/13_mag_personal_memory/parts"), "06. Individual parts/ subdirs created")

print(f"MILESTONE 10A (30x60 HYBRID SCAFFOLD) RESULTS: {p} / {p + fail} PASSED")
sys.exit(0 if fail == 0 else 1)
