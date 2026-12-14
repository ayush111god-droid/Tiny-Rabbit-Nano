#!/usr/bin/env python3
import os, sys, shutil, copy
sys.path.insert(0, os.path.abspath("tools"))
import gluttony_refinery as gr

passed = failed = 0
def check(cond, label):
    global passed, failed
    if cond: passed += 1
    else: failed += 1; print(f"[FAIL] {label}")

KEY = "AKM_LOCAL_TEST_KEY_V31"
ROOT = "build/tr_m5_test"
shutil.rmtree(ROOT, ignore_errors=True)
os.makedirs(os.path.join(ROOT, "vault", "boot_index"), exist_ok=True)

check(gr.check_fat32_size(1500 * 1024 * 1024), "01. 1.5 GiB donor passes FAT32 guard")
check(not gr.check_fat32_size(4200 * 1024 * 1024), "02. Adversarial: 4.2 GiB blocked by FAT32 guard")

cq = os.path.join(ROOT, "vault", "boot_index", "curiosity_queue.txt")
with open(cq, "w", encoding="utf-8") as f:
    f.write("1797228000|esp32 spi flash voltage\n1797228005|esp32 spi flash voltage\n1797228010|vc02 uart pins\n")
items = gr.read_curiosity_queue(ROOT)
check(len(items) == 2 and items[0]["query"] == "esp32 spi flash voltage", "03. Curiosity queue parsed & deduped")

body = {
    "target_epoch": 2,
    "records": [
        {"key": "vc02_uart", "value": "TX1=B7 RX1=B6 115200 8N1", "source_kind": "OBSERVATION", "slot_1800_id": 412},
        {"key": "ohms_law", "value": "V = I * R", "source_kind": "MATH_VERIFIED", "slot_1800_id": 801}
    ]
}
signed = gr.sign_pack(body, KEY)
ok, out_path = gr.promote_pack(ROOT, signed, KEY)
check(ok and os.path.isfile(out_path), "04. Valid signed pack passes EvolutionGate and writes /inbox")

tampered = copy.deepcopy(signed)
tampered["body"]["records"][0]["value"] = "TX1=B7 RX1=B6 9600 8N1"
ok, reason = gr.evolution_gate(tampered, KEY)
check(not ok and reason == "SIGNATURE_INVALID", "05. Adversarial: 1-byte tamper rejected")

ok, reason = gr.evolution_gate(signed, "WRONG_KEY")
check(not ok and reason == "SIGNATURE_INVALID", "06. Adversarial: Wrong signing key rejected")

unc = {"target_epoch": 2, "records": [{"key": "guess", "value": "maybe 3.3V", "source_kind": "UNCERTAIN", "slot_1800_id": 10}]}
ok, reason = gr.evolution_gate(gr.sign_pack(unc, KEY), KEY)
check(not ok and "UNCERTAIN_BLOCKED" in reason, "07. Adversarial: UNCERTAIN blocked by PRAMANA gate")

bad_slot = {"target_epoch": 2, "records": [{"key": "x", "value": "y", "source_kind": "OBSERVATION", "slot_1800_id": 1801}]}
ok, reason = gr.evolution_gate(gr.sign_pack(bad_slot, KEY), KEY)
check(not ok and "INVALID_SLOT" in reason, "08. Adversarial: slot_1800_id > 1800 rejected")

dup = {"target_epoch": 2, "records": [
    {"key": "baud", "value": "115200", "source_kind": "OBSERVATION", "slot_1800_id": 1},
    {"key": "BAUD", "value": "9600", "source_kind": "OBSERVATION", "slot_1800_id": 2}
]}
ok, reason = gr.evolution_gate(gr.sign_pack(dup, KEY), KEY)
check(not ok and "DUPLICATE_KEY" in reason, "09. Adversarial: Duplicate key in batch rejected")

print(f"MILESTONE 5 (GLUTTONY+GATE) RESULTS: {passed} / {passed + failed} PASSED")
sys.exit(0 if failed == 0 else 1)
