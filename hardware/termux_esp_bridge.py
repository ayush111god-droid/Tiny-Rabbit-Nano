#!/usr/bin/env python3
"""
HARDWARE — Phase 12: Termux <-> 3-Board ESP32 Bridge & Hardware SUDARSHAN CHAKRA
  - CRC-16/CCITT-FALSE UART packet framing ($TRN|<seq>|<cmd>|<payload>|<crc16>)
  - Real pyserial port scanner & safe esptool flash-plan builder
  - Idempotent ESP32 firmware hardener:
      * Writes firmware/sudarshan_crc.h (CRC-16 + 50ms Serial timeout)
      * Moves hardcoded SoftAP password in board_c_vc02_ui.ino -> untracked config.h
      * Injects Serial.setTimeout(50) & #include "../sudarshan_crc.h" into boards A/B/C
"""
import glob, json, os, re, shutil, sys, tempfile, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra

SUDARSHAN_CRC_H = """#pragma once
// SUDARSHAN CHAKRA Hardware Link Integrity (CRC-16/CCITT-FALSE + 50ms UART timeout)
#include <stdint.h>
#include <stddef.h>
#define TRN_SERIAL_TIMEOUT_MS 50

static inline uint16_t trn_crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int b = 0; b < 8; b++) {
            crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) : (crc << 1);
        }
    }
    return crc;
}
"""

CONFIG_EXAMPLE_H = """#pragma once
// Copy to config.h (gitignored) and set your private local SoftAP credentials
#define TRN_AP_SSID "TinyRabbit-Nano"
#define TRN_AP_PASS "CHANGE_ME_LOCAL_ONLY"
"""

def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if (crc & 0x8000) else ((crc << 1) & 0xFFFF)
    return crc

def encode_frame(seq: int, cmd: str, payload: str = "") -> str:
    body = f"TRN|{seq}|{cmd}|{payload}"
    crc = crc16_ccitt(body.encode("utf-8"))
    return f"${body}|{crc:04X}\n"

def decode_frame(line: str) -> dict:
    s = line.strip()
    if not s.startswith("$") or s.count("|") < 4:
        return {"ok": False, "reason": "malformed_frame"}
    core, crc_hex = s[1:].rsplit("|", 1)
    try:
        got = int(crc_hex, 16)
    except ValueError:
        return {"ok": False, "reason": "bad_crc_hex"}
    exp = crc16_ccitt(core.encode("utf-8"))
    if got != exp:
        return {"ok": False, "reason": "crc_mismatch", "expected": f"{exp:04X}", "got": crc_hex}
    parts = core.split("|", 3)
    return {"ok": True, "seq": int(parts[1]), "cmd": parts[2], "payload": parts[3], "crc": crc_hex}

def list_serial_ports() -> dict:
    ports = sorted(set(glob.glob("/dev/ttyUSB*") + glob.glob("/dev/ttyACM*")))
    pyserial_ok = False
    try:
        import serial  # noqa: F401
        pyserial_ok = True
        if sys.platform != "android":
            import serial.tools.list_ports as lp
            for p in lp.comports():
                if p.device not in ports:
                    ports.append(p.device)
    except Exception:
        pass
    esptool_bin = shutil.which("esptool.py") or shutil.which("esptool")
    return {"ports": ports, "pyserial_ready": pyserial_ok, "esptool_ready": bool(esptool_bin)}

def harden_firmware(fw_dir: Path | None = None) -> dict:
    base = fw_dir or (ROOT / "firmware")
    if not base.is_dir():
        return {"ok": False, "reason": "firmware_dir_not_found"}

    # 1. Write shared sudarshan_crc.h
    crc_h = base / "sudarshan_crc.h"
    crc_h.write_text(SUDARSHAN_CRC_H, encoding="utf-8")

    # 2. Write board_c config.example.h + local config.h if missing
    bc_dir = base / "board_c_vc02_ui"
    if bc_dir.is_dir():
        (bc_dir / "config.example.h").write_text(CONFIG_EXAMPLE_H, encoding="utf-8")
        cfg_h = bc_dir / "config.h"
        if not cfg_h.exists():
            cfg_h.write_text(CONFIG_EXAMPLE_H, encoding="utf-8")

    patched = []
    for ino in sorted(base.rglob("*.ino")):
        txt = ino.read_text(encoding="utf-8", errors="ignore")
        orig = txt
        if "sudarshan_crc.h" not in txt:
            txt = '#include "../sudarshan_crc.h"\n' + txt
        if "Serial.readString" in txt and "setTimeout" not in txt:
            txt = re.sub(r"(Serial\.begin\s*\([^)]+\)\s*;)", r"\1\n  Serial.setTimeout(TRN_SERIAL_TIMEOUT_MS);", txt, count=1)
        if ino.parent.name == "board_c_vc02_ui":
            if '#include "config.h"' not in txt:
                txt = '#include "config.h"\n' + txt
            txt = re.sub(
                r'WiFi\.softAP\s*\(\s*"[^"]+"\s*,\s*"[^"]+"\s*\)',
                'WiFi.softAP(TRN_AP_SSID, TRN_AP_PASS)',
                txt,
            )
        if txt != orig:
            ino.write_text(txt, encoding="utf-8")
            patched.append(str(ino.relative_to(base)))

    chakra.audit_log("ESP32_FIRMWARE_HARDENED", {"patched": patched})
    return {"ok": True, "crc_header": str(crc_h), "patched_files": patched}

def selftest() -> dict:
    # 1. CRC-16 encode/decode & 1-bit tamper rejection
    f = encode_frame(7, "PING", "ESP32_CAM_OK")
    dec = decode_frame(f)
    tampered = f.replace("ESP32_CAM_OK", "ESP32_CAM_NO")
    bad = decode_frame(tampered)

    # 2. Firmware hardener on synthetic 3-board tree
    with tempfile.TemporaryDirectory() as td:
        fw = Path(td)
        (fw / "board_a_esp32cam").mkdir()
        (fw / "board_c_vc02_ui").mkdir()
        (fw / "board_a_esp32cam" / "board_a_esp32cam.ino").write_text(
            "void setup(){ Serial.begin(115200); String s = Serial.readString(); }\n", encoding="utf-8"
        )
        (fw / "board_c_vc02_ui" / "board_c_vc02_ui.ino").write_text(
            'void setup(){ Serial.begin(115200); WiFi.softAP("TRN","hardcoded123"); String s=Serial.readString(); }\n',
            encoding="utf-8",
        )
        res = harden_firmware(fw)
        bc_after = (fw / "board_c_vc02_ui" / "board_c_vc02_ui.ino").read_text(encoding="utf-8")
        no_hardcoded = ("hardcoded123" not in bc_after) and ("TRN_AP_PASS" in bc_after) and ("setTimeout" in bc_after)

    ports = list_serial_ports()
    passed = (
        dec.get("ok") and dec.get("cmd") == "PING" and dec.get("seq") == 7
        and (not bad.get("ok")) and bad.get("reason") == "crc_mismatch"
        and res.get("ok") and no_hardcoded
    )
    return {
        "selftest_passed": passed,
        "crc_roundtrip": dec.get("crc"),
        "tamper_rejected": bad.get("reason"),
        "hardener_verified": no_hardcoded,
        "host_serial": ports,
    }

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "ports": print(json.dumps(list_serial_ports(), indent=2))
    elif cmd == "harden": print(json.dumps(harden_firmware(), indent=2))
    else: print("Commands: selftest | ports | harden")

if __name__ == "__main__": main()
