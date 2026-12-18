#!/usr/bin/env python3
import os, shutil, sys
sys.path.insert(0, "tools")
from matrix_tracker import LivingMatrix, DOMAINS

p = fail = 0
def chk(c, name):
    global p, fail
    if c: p += 1
    else: fail += 1; print(f"[FAIL] {name}")

os.makedirs("build/m10a", exist_ok=True)
db = "build/m10a/matrix.json"
if os.path.exists(db): os.remove(db)

m = LivingMatrix(db)
s = m.summary()
chk(s["domains"] == 30 and s["base_capacity"] == 1800, "01. 30 domains x 60 = 1800 base")
chk(s["has_mag_60"] and DOMAINS[12] == "mag_personal_memory", "02. D13 MAG 60 locked")

valid = {
    "impl_file": "include/tr_slab_vault.hpp", "test_file": "tests/test_slice2b_vault.cpp",
    "benchmark": "13/13 pass <2ms", "failure_mode": "power cut mid-write",
    "rollback_path": "KALACHAKRA A/B superblock", "evidence": "CI green M02"
}
k = m.mark_verified("mag_personal_memory", 1, valid)
chk(k == "mag_personal_memory:01", "03. Verified MAG slot 01 persisted")

bad_rejected = False
try:
    m.mark_verified("mag_personal_memory", 2, {"impl_file": "x"})
except ValueError:
    bad_rejected = True
chk(bad_rejected, "04. Adversarial: incomplete evidence rejected")

oob_rejected = False
try:
    m.mark_verified("mag_personal_memory", 61, valid)
except ValueError:
    oob_rejected = True
chk(oob_rejected, "05. Adversarial: slot >60 rejected for base")

ek = m.evolve_slot("multimodal_ubrl", "SHILPA-KITBASH Girih shader", valid)
chk(ek == "E1801:multimodal_ubrl", "06. Living evolution creates slot E1801+")

m2 = LivingMatrix(db)
s2 = m2.summary()
chk(s2["verified_base"] == 1 and s2["evolved_beyond_1800"] == 1, "07. Reload persistence verified")

shutil.rmtree("build/m10a", ignore_errors=True)
print(f"MILESTONE 10A (LIVING 1800+ MATRIX) RESULTS: {p} / {p + fail} PASSED")
sys.exit(0 if fail == 0 else 1)
