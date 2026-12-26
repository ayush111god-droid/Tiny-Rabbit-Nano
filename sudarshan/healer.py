#!/usr/bin/env python3
"""SUDARSHAN CHAKRA — Phase 2: 6-Stage Auto-Healer + Tridosha Watchdog + Ojas Immunity"""
import importlib.util, json, os, platform, shutil, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "sudarshan"))
sys.path.insert(0, str(ROOT / "gluttony"))
import chakra

VAULT = ROOT / "vault" / "sudarshan"
QUARANTINE = VAULT / "quarantine"
IMMUNITY_LOG = VAULT / "immunity_log.json"
ORGAN_MAP = ROOT / "gluttony" / "organs" / "organ_map.json"
CURIOSITY = ROOT / "gluttony" / "curiosity.json"

def sense_vitals() -> dict:
    cpus, mem_total_mb, mem_avail_mb = os.cpu_count() or 2, 0, 0
    meminfo = Path("/proc/meminfo")
    if meminfo.exists():
        for ln in meminfo.read_text(encoding="utf-8", errors="ignore").splitlines():
            if ln.startswith("MemTotal:"): mem_total_mb = int(ln.split()[1]) // 1024
            elif ln.startswith("MemAvailable:"): mem_avail_mb = int(ln.split()[1]) // 1024
    temps = []
    tz = Path("/sys/class/thermal")
    if tz.exists():
        for p in tz.glob("thermal_zone*/temp"):
            try:
                v = int(p.read_text().strip())
                c = v / 1000.0 if v > 200 else float(v)
                if 5.0 <= c <= 110.0: temps.append(c)
            except Exception: pass
    max_temp = round(max(temps), 1) if temps else None
    free_gb = round(shutil.disk_usage(ROOT).free / (1024**3), 2)
    arch = platform.machine().lower()
    if mem_total_mb >= 14000 and "x86" in arch: tier, rec_t = "DESKTOP_PRO", max(4, cpus // 2)
    elif mem_total_mb <= 8500 or "aarch64" in arch or "arm" in arch: tier, rec_t = "MOBILE_ARM64", 2
    else: tier, rec_t = "WORKSTATION", max(2, cpus // 2)
    pitta_hot = (max_temp is not None and max_temp >= 42.0) or (0 < mem_avail_mb < 1200)
    if pitta_hot: rec_t = 1
    return {"tier": tier, "arch": arch, "cpus": cpus, "mem_total_mb": mem_total_mb,
            "mem_avail_mb": mem_avail_mb, "max_temp_c": max_temp, "free_gb": free_gb,
            "pitta_overload": pitta_hot, "recommended_threads": rec_t}

def _record_immunity(sig: str, action: str, ok: bool):
    VAULT.mkdir(parents=True, exist_ok=True)
    db = json.loads(IMMUNITY_LOG.read_text(encoding="utf-8")) if IMMUNITY_LOG.exists() else {}
    e = db.get(sig, {"action": action, "hits": 0, "successes": 0, "last_ts": 0})
    e["hits"] += 1; e["successes"] += (1 if ok else 0); e["last_ts"] = int(time.time())
    db[sig] = e; IMMUNITY_LOG.write_text(json.dumps(db, indent=2), encoding="utf-8")

def kapha_cleanup() -> list:
    removed = []
    for pat in ("*.tmp", "*.bak"):
        for p in ROOT.rglob(pat):
            if ".git" in p.parts: continue
            try: p.unlink(); removed.append(str(p.relative_to(ROOT)))
            except OSError: pass
    staging = ROOT / "gluttony" / "staging"
    if staging.exists():
        for p in staging.iterdir():
            try:
                p.unlink() if p.is_file() else shutil.rmtree(p)
                removed.append(str(p.relative_to(ROOT)))
            except OSError: pass
    if removed: _record_immunity("KAPHA_BLOAT", "purge_tmp_and_staging", True)
    return removed

def prakopa_repair_json() -> list:
    repaired = []
    for path, dval in {CURIOSITY: []}.items():
        if path.exists():
            try: json.loads(path.read_text(encoding="utf-8"))
            except Exception:
                path.write_text(json.dumps(dval, indent=2), encoding="utf-8")
                repaired.append(str(path.relative_to(ROOT)))
                _record_immunity(f"JSON_CORRUPT:{path.name}", "reset_valid_json", True)
    return repaired

def vata_quarantine_bad_tools() -> list:
    if not ORGAN_MAP.exists(): return []
    try: omap = json.loads(ORGAN_MAP.read_text(encoding="utf-8"))
    except Exception: return []
    QUARANTINE.mkdir(parents=True, exist_ok=True)
    quarantined = []
    for name, meta in list(omap.items()):
        p, ok = ROOT / meta.get("file", ""), False
        if p.exists():
            try:
                spec = importlib.util.spec_from_file_location(f"qchk_{name}", p)
                mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
                fn = getattr(mod, name, None)
                if callable(fn):
                    te = meta.get("test", "")
                    ok = True if not te else bool(eval(te, mod.__dict__))
            except Exception: ok = False
        if not ok:
            (QUARANTINE / f"{name}.json").write_text(json.dumps({"tool": name, "meta": meta, "ts": int(time.time())}, indent=2), encoding="utf-8")
            del omap[name]; quarantined.append(name)
            _record_immunity(f"TOOL_FAIL:{name}", "quarantine_module", True)
    if quarantined:
        ORGAN_MAP.write_text(json.dumps(omap, indent=2), encoding="utf-8")
        chakra.audit_log("VATA_QUARANTINE", {"tools": quarantined})
    return quarantined

def full_heal() -> dict:
    t0 = time.perf_counter()
    vitals = sense_vitals()
    json_fixed = prakopa_repair_json()
    gc_cleaned = kapha_cleanup()
    core_heal = chakra.heal()
    quarantined = vata_quarantine_bad_tools()
    if quarantined: chakra.seal()
    v_after = chakra.verify()
    mode = "HEALTHY" if v_after["ok"] else "SAMADHI_LOCKDOWN"
    if mode == "SAMADHI_LOCKDOWN": chakra.audit_log("SAMADHI_LOCKDOWN", {"verify": v_after})
    return {"mode": mode, "ms": round((time.perf_counter()-t0)*1000, 2), "vitals": vitals,
            "json_repaired": json_fixed, "kapha_cleaned": gc_cleaned, "core_heal": core_heal, "vata_quarantined": quarantined}

def selftest() -> dict:
    junk = ROOT / "gluttony" / "test_junk.tmp"; junk.write_text("junk", encoding="utf-8")
    CURIOSITY.parent.mkdir(parents=True, exist_ok=True); CURIOSITY.write_text("{BROKEN_JSON", encoding="utf-8")
    orig_omap = ORGAN_MAP.read_text(encoding="utf-8"); omap = json.loads(orig_omap)
    bad_file = ROOT / "gluttony" / "organs" / "_bad_selftest.py"
    bad_file.write_text("def _bad_selftest(): raise RuntimeError('boom')\n", encoding="utf-8")
    omap["_bad_selftest"] = {"file": "gluttony/organs/_bad_selftest.py", "test": "_bad_selftest()==1"}
    ORGAN_MAP.write_text(json.dumps(omap, indent=2), encoding="utf-8")
    chakra.seal()
    res = full_heal()
    bad_file.unlink(missing_ok=True); (QUARANTINE / "_bad_selftest.json").unlink(missing_ok=True)
    ORGAN_MAP.write_text(orig_omap, encoding="utf-8"); chakra.seal()
    passed = (res["mode"]=="HEALTHY" and "gluttony/test_junk.tmp" in res["kapha_cleaned"]
              and "gluttony/curiosity.json" in res["json_repaired"] and "_bad_selftest" in res["vata_quarantined"]
              and IMMUNITY_LOG.exists())
    return {"selftest_passed": passed, "tier": res["vitals"]["tier"], "recommended_threads": res["vitals"]["recommended_threads"],
            "kapha_cleaned": res["kapha_cleaned"], "json_repaired": res["json_repaired"],
            "vata_quarantined": res["vata_quarantined"], "ms": res["ms"]}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "heal"
    if cmd == "vitals": print(json.dumps(sense_vitals(), indent=2))
    elif cmd == "heal": print(json.dumps(full_heal(), indent=2))
    elif cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "immunity": print(IMMUNITY_LOG.read_text(encoding="utf-8") if IMMUNITY_LOG.exists() else "{}")
    else: print("Commands: vitals | heal | selftest | immunity")

if __name__ == "__main__": main()
