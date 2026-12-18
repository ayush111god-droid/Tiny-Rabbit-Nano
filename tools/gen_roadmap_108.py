#!/usr/bin/env python3
"""Generate docs/ROADMAP_108_PHASES.md from the 30 domains + 18 finish phases."""
import sys
sys.path.insert(0, "tools")
from init_domains import DOMAINS

SUBS = [
    ("A", "Parts 01-20: Core Structures & Primitives"),
    ("B", "Parts 21-40: Deep Algorithms & Ancient Formalisms"),
    ("C", "Parts 41-60: Optimization, Adversarial Tests & Benchmarks"),
]
FINAL_18 = [
    (91, "Layer-2 Refinery: Knowledge (565) + Memory (176) Chambers"),
    (92, "Layer-2 Refinery: Reasoning (356) + Causal (91) Chambers"),
    (93, "Layer-2 Refinery: Language (140) + Multilingual (49) Chambers"),
    (94, "Layer-2 Refinery: Process (156) + Graph (100) Chambers"),
    (95, "Layer-2 Refinery: Math (66) + Geometry (25) Chambers"),
    (96, "Layer-2 Refinery: Optimization (39) + Classification (37) + 15 GB Harvester"),
    (97, "DARWIN-GODEL Sandbox: Clone, Mutate & clang++ -Werror Gate"),
    (98, "DARWIN-GODEL Promotion: PRAMANA Verifier & KALACHAKRA Rollback"),
    (99, "Living Matrix Evolution: Auto-Register Verified E1801+ Capabilities"),
    (100, "GLUTTONY Consumption 1/5: Devour, Refine & Verify Donor Model #1"),
    (101, "GLUTTONY Consumption 2/5: Devour, Refine & Verify Donor Model #2"),
    (102, "GLUTTONY Consumption 3/5: Devour, Refine & Verify Donor Model #3"),
    (103, "GLUTTONY Consumption 4/5: Devour, Refine & Verify Donor Model #4"),
    (104, "GLUTTONY Consumption 5/5: Devour, Refine & Verify Donor Model #5"),
    (105, "Hardware Bring-Up 1: ESP32-CAM + SHILPA-KITBASH Image Gen + OV2640"),
    (106, "Hardware Bring-Up 2: Board B/C 921.6K COBS Bus + VC-02 + ROBOT_STOP"),
    (107, "Cross-Platform Parity: ESP32 <-> Termux <-> PC Mesh Acceptance"),
    (108, "Final 1,800+ System Lock: Full Audit, Zero-Stub CI & Release Tag"),
]

lines = ["# Tiny Rabbit : Nano — Complete 108-Phase Master Roadmap\n"]
lines.append("Seeded foundation: M00-M09 + M10A (30x60 hybrid scaffold) complete.\n")
lines.append("## Phases 001-090: 30 Domains x 3 Sub-Phases (1,800 Base Parts)\n")
p = 1
for idx, (slug, title, _) in enumerate(DOMAINS, 1):
    for code, desc in SUBS:
        lines.append(f"- [ ] Phase {p:03d} (D{idx:02d}-{code}): {title} — {desc}")
        p += 1
lines.append("\n## Phases 091-108: Layer-2 Refinery, Self-Evolution, 5-Model GLUTTONY & Hardware\n")
for num, title in FINAL_18:
    lines.append(f"- [ ] Phase {num:03d}: {title}")

with open("docs/ROADMAP_108_PHASES.md", "w") as f:
    f.write("\n".join(lines) + "\n")
print(f"Generated docs/ROADMAP_108_PHASES.md ({p - 1 + len(FINAL_18)} phases).")
