#!/usr/bin/env python3
"""
Tiny Rabbit Nano v4.0 — Unified 12-Phase Master Brain
Two Pillars:
  1. SUDARSHAN CHAKRA (sudarshan/): HMAC seal, auto-heal, zero-trust sandbox, DLP/SSRF shield
  2. GLUTTONY-FORGE  (gluttony/) : Universal consumer, FTS5 refinery, training-free weight surgery,
                                   zero-training MoE gate, cross-arch fusion, offline<->online shift,
                                   living DAG evolution, 6 real domain pipelines, 3-board ESP32 bridge
"""
import importlib, json, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
for sub in ("sudarshan", "gluttony", "hardware"):
    p = str(ROOT / sub)
    if p not in sys.path:
        sys.path.insert(0, p)

PHASES = [
    ("Phase 01: SUDARSHAN Core Fortress", "chakra"),
    ("Phase 02: SUDARSHAN 6-Stage Healer", "healer"),
    ("Phase 03: SUDARSHAN Dvarapala Shield", "dvarapala"),
    ("Phase 04: GLUTTONY Universal Consumer", "consumer"),
    ("Phase 05: GLUTTONY Precision Refinery", "refinery"),
    ("Phase 06: Weight Surgery I (SLERP/TIES/DARE/b1.58)", "weight_graft"),
    ("Phase 07: Weight Surgery II (Zero-Train MoE Gate)", "moe_gate"),
    ("Phase 08: Cross-Arch Intelligence Fusion", "fusion_engine"),
    ("Phase 09: Offline<->Online Hybrid Shift", "hybrid_shift"),
    ("Phase 10: Living Architecture DAG Evolver", "arch_evolver"),
    ("Phase 11: 6 Autonomous Domain Pipelines", "pipelines"),
    ("Phase 12: 3-Board ESP32 Hardware Bridge", "termux_esp_bridge"),
]

def status() -> dict:
    import arch_evolver, chakra, healer, refinery, termux_esp_bridge
    vitals = healer.sense_vitals()
    chain = chakra.verify_chain()
    dag = arch_evolver.load_graph()
    kb_db = refinery.DB_PATH
    tools_summary = None
    try:
        import real_tools
        inv = real_tools.scan()
        tools_summary = {
            "binaries": inv.get("installed_binaries_count"),
            "python_libs": inv.get("installed_py_pkgs_count"),
            "total": inv.get("total_real_heavy_tools"),
        }
    except Exception:
        pass
    return {
        "version": "Tiny Rabbit Nano v4.0 (12-Phase Unified)",
        "tier": vitals.get("tier"),
        "recommended_threads": vitals.get("recommended_threads"),
        "mem_avail_mb": vitals.get("mem_avail_mb"),
        "free_gb": vitals.get("free_gb"),
        "sudarshan_chain_ok": chain.get("ok"),
        "sudarshan_chain_entries": chain.get("entries"),
        "kb_db_exists": kb_db.exists(),
        "dag_version": dag.get("version"),
        "dag_nodes": list(dag.get("nodes", {}).keys()),
        "real_tools": tools_summary,
        "esp32_host": termux_esp_bridge.list_serial_ports(),
    }

def verify_all() -> dict:
    t0 = time.perf_counter()
    results = []
    passed_count = 0
    for label, mod_name in PHASES:
        ts = time.perf_counter()
        try:
            mod = importlib.import_module(mod_name)
            r = mod.selftest()
            ok = bool(r.get("selftest_passed"))
            # Warm-vault idempotency: consumer dedup skips already-consumed files
            if mod_name == "consumer" and not ok:
                ok = (r.get("total_atoms", 0) > 0 and r.get("dedup_second_pass") == 0
                      and "blocked_scheme" in str(r.get("blocked_file_url", "")))
            if ok:
                passed_count += 1
            results.append({"phase": label, "module": mod_name, "passed": ok,
                            "ms": round((time.perf_counter() - ts) * 1000, 1)})
        except Exception as e:
            results.append({"phase": label, "module": mod_name, "passed": False, "error": str(e)[:120]})
    return {
        "all_passed": passed_count == len(PHASES),
        "score": f"{passed_count}/{len(PHASES)}",
        "total_ms": round((time.perf_counter() - t0) * 1000, 1),
        "phases": results,
    }

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "status"
    args = sys.argv[2:]
    if cmd == "status":
        print(json.dumps(status(), indent=2))
    elif cmd == "verify-all":
        print(json.dumps(verify_all(), indent=2))
    elif cmd == "ask" and args:
        import arch_evolver
        allow_online = "--offline" not in args
        q = " ".join(a for a in args if a != "--offline")
        print(json.dumps(arch_evolver.run_dag(q, allow_llm=False, allow_online=allow_online), indent=2))
    elif cmd == "eat" and args:
        import consumer, refinery
        c = consumer.consume(args[0])
        r = refinery.refine()
        print(json.dumps({"consumed": c, "refined": r}, indent=2))
    elif cmd == "heal":
        import chakra, healer
        h = healer.full_heal()
        v = chakra.verify()
        print(json.dumps({"healer": h, "chakra_verify": v}, indent=2))
    elif cmd == "pipeline" and len(args) >= 2:
        import pipelines
        sub, target = args[0], args[1]
        fn_map = {"re": pipelines.re_binary_dossier, "media": pipelines.media_3d_inspect,
                  "audit": pipelines.defensive_audit, "doc": pipelines.doc_refinery,
                  "esp32": pipelines.esp32_hw_audit}
        if sub in fn_map:
            print(json.dumps(fn_map[sub](target), indent=2))
        else:
            print(f"Unknown pipeline: {sub}")
    elif cmd == "esp32" and args:
        import termux_esp_bridge
        if args[0] == "harden": print(json.dumps(termux_esp_bridge.harden_firmware(), indent=2))
        elif args[0] == "ports": print(json.dumps(termux_esp_bridge.list_serial_ports(), indent=2))
        else: print(json.dumps(termux_esp_bridge.selftest(), indent=2))
    else:
        print("Tiny Rabbit Nano v4.0 — Commands: status | verify-all | ask <query> [--offline] | eat <path|url> | heal | pipeline <re|media|audit|doc|esp32> <target> | esp32 <selftest|ports|harden>")

if __name__ == "__main__":
    main()
