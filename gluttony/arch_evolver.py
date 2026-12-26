#!/usr/bin/env python3
"""
GLUTTONY — Phase 10: Structural Self-Adaptation & Living Architecture Graph
  - Maintains a live directed acyclic graph (DAG) in gluttony/arch_graph.json
  - Chameleon hardware-tier filtering (ESP32 / MOBILE_ARM64 / DESKTOP_PRO)
  - Dynamic node/plugin grafting gated by:
      1. Sudarshan Chakra DLP scan (chakra.scan_dlp)
      2. Sudarshan Dvarapala AST + isolated Python sandbox (dvarapala.safe_exec_python)
      3. Kahn topological cycle check
      4. Atomic os.replace() commit + regression test + automatic rollback on failure
"""
import copy, json, os, sys, time
from collections import deque
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "gluttony"))
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra, dvarapala, healer, hybrid_shift

GRAPH_PATH = ROOT / "gluttony" / "arch_graph.json"
PLUGINS_DIR = ROOT / "gluttony" / "plugins"

DEFAULT_GRAPH = {
    "version": 1,
    "updated_at": "",
    "nodes": {
        "dvarapala_guard": {
            "kind": "guard", "module": "chakra", "fn": "scan_dlp",
            "enabled": True, "critical": True, "tiers": ["ESP32", "MOBILE_ARM64", "DESKTOP_PRO"],
            "runs": 0, "fails": 0, "avg_ms": 0.0
        },
        "chameleon_vitals": {
            "kind": "vitals", "module": "healer", "fn": "sense_vitals",
            "enabled": True, "critical": True, "tiers": ["ESP32", "MOBILE_ARM64", "DESKTOP_PRO"],
            "runs": 0, "fails": 0, "avg_ms": 0.0
        },
        "hybrid_core": {
            "kind": "reasoner", "module": "hybrid_shift", "fn": "hybrid_ask",
            "enabled": True, "critical": True, "tiers": ["MOBILE_ARM64", "DESKTOP_PRO"],
            "runs": 0, "fails": 0, "avg_ms": 0.0
        },
    },
    "edges": [
        ["dvarapala_guard", "chameleon_vitals"],
        ["chameleon_vitals", "hybrid_core"],
    ],
}

def _atomic_write_json(path: Path, data: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_text(json.dumps(data, indent=2), encoding="utf-8")
    os.replace(tmp, path)

def load_graph() -> dict:
    if not GRAPH_PATH.exists():
        g = copy.deepcopy(DEFAULT_GRAPH)
        g["updated_at"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
        _atomic_write_json(GRAPH_PATH, g)
        return g
    try:
        return json.loads(GRAPH_PATH.read_text(encoding="utf-8"))
    except Exception:
        g = copy.deepcopy(DEFAULT_GRAPH)
        g["updated_at"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
        _atomic_write_json(GRAPH_PATH, g)
        return g

def toposort(graph: dict) -> tuple[bool, list[str]]:
    nodes = list(graph.get("nodes", {}).keys())
    indeg = {n: 0 for n in nodes}
    adj = {n: [] for n in nodes}
    for e in graph.get("edges", []):
        if len(e) < 2: continue
        u, v = e[0], e[1]
        if u not in indeg or v not in indeg:
            return False, []
        adj[u].append(v)
        indeg[v] += 1
    q = deque([n for n in nodes if indeg[n] == 0])
    order = []
    while q:
        u = q.popleft()
        order.append(u)
        for v in adj[u]:
            indeg[v] -= 1
            if indeg[v] == 0:
                q.append(v)
    return (len(order) == len(nodes)), order

def plan_for_tier(graph: dict, tier: str) -> list[str]:
    ok, order = toposort(graph)
    if not ok:
        return []
    nodes = graph["nodes"]
    return [
        n for n in order
        if nodes[n].get("enabled", True) and tier in nodes[n].get("tiers", ["MOBILE_ARM64"])
    ]

def propose_plugin(node_id: str, code: str, test_expr: str, expected_substr: str,
                   after_node: str = "chameleon_vitals", before_node: str = "hybrid_core",
                   tiers: list[str] | None = None) -> dict:
    # 1. Name & DLP gate
    if not node_id.replace("_", "").isalnum() or len(node_id) > 40:
        return {"ok": False, "reason": "invalid_node_id"}
    dlp_hits = chakra.scan_dlp(code + "\n" + test_expr)
    if dlp_hits:
        chakra.audit_log("ARCH_PLUGIN_DLP_BLOCK", {"node": node_id, "hits": dlp_hits})
        return {"ok": False, "reason": f"dlp_blocked:{','.join(dlp_hits)}"}

    # 2. Sudarshan Dvarapala AST + sandbox gate
    assertion = f"{json.dumps(expected_substr)} in str({test_expr})"
    sb = dvarapala.safe_exec_python(code, assertion)
    if not sb.get("ok"):
        chakra.audit_log("ARCH_PLUGIN_SANDBOX_BLOCK", {"node": node_id, "reason": sb.get("reason")})
        return {"ok": False, "reason": f"sandbox_rejected:{sb.get('reason', 'exec_fail')}"}

    # 3. Candidate DAG + cycle check
    cur = load_graph()
    backup = copy.deepcopy(cur)
    cand = copy.deepcopy(cur)
    cand["version"] = int(cur.get("version", 1)) + 1
    cand["updated_at"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    cand["nodes"][node_id] = {
        "kind": "plugin", "module": f"plugins.{node_id}", "fn": "run",
        "enabled": True, "critical": False,
        "tiers": tiers or ["ESP32", "MOBILE_ARM64", "DESKTOP_PRO"],
        "runs": 0, "fails": 0, "avg_ms": 0.0
    }
    if after_node in cand["nodes"]:
        edge_a = [after_node, node_id]
        if edge_a not in cand["edges"]: cand["edges"].append(edge_a)
    if before_node and before_node in cand["nodes"]:
        edge_b = [node_id, before_node]
        if edge_b not in cand["edges"]: cand["edges"].append(edge_b)

    ok_dag, order = toposort(cand)
    if not ok_dag:
        chakra.audit_log("ARCH_CYCLE_BLOCKED", {"node": node_id})
        return {"ok": False, "reason": "cycle_detected"}

    # 4. Atomic commit + regression check + rollback on failure
    PLUGINS_DIR.mkdir(parents=True, exist_ok=True)
    plugin_file = PLUGINS_DIR / f"{node_id}.py"
    tmp_py = plugin_file.with_suffix(".py.tmp")
    tmp_py.write_text(code, encoding="utf-8")
    os.replace(tmp_py, plugin_file)
    _atomic_write_json(GRAPH_PATH, cand)

    # Regression: verify baseline exact math still works through DAG
    reg = run_dag("solve: x^2 - 4 = 0", allow_llm=False, allow_online=False)
    if not reg.get("ok") or reg.get("final", {}).get("answer") != ["-2", "2"]:
        _atomic_write_json(GRAPH_PATH, backup)
        if plugin_file.exists(): plugin_file.unlink()
        chakra.audit_log("ARCH_ROLLBACK", {"node": node_id})
        return {"ok": False, "reason": "regression_failed_rolled_back"}

    chakra.audit_log("ARCH_EVOLVED", {"node": node_id, "version": cand["version"]})
    return {"ok": True, "version": cand["version"], "order": order, "plugin_file": str(plugin_file)}

def add_edge(u: str, v: str) -> dict:
    cur = load_graph()
    cand = copy.deepcopy(cur)
    if [u, v] not in cand["edges"]:
        cand["edges"].append([u, v])
    ok_dag, order = toposort(cand)
    if not ok_dag:
        chakra.audit_log("ARCH_CYCLE_BLOCKED", {"edge": [u, v]})
        return {"ok": False, "reason": "cycle_detected"}
    cand["version"] = int(cur.get("version", 1)) + 1
    cand["updated_at"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    _atomic_write_json(GRAPH_PATH, cand)
    return {"ok": True, "order": order}

def remove_node(node_id: str) -> dict:
    cur = load_graph()
    if node_id not in cur["nodes"] or cur["nodes"][node_id].get("critical"):
        return {"ok": False, "reason": "cannot_remove_critical_or_missing"}
    cur["nodes"].pop(node_id, None)
    cur["edges"] = [e for e in cur["edges"] if node_id not in e]
    cur["version"] = int(cur.get("version", 1)) + 1
    cur["updated_at"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    _atomic_write_json(GRAPH_PATH, cur)
    pf = PLUGINS_DIR / f"{node_id}.py"
    if pf.exists(): pf.unlink()
    return {"ok": True, "removed": node_id}

def run_dag(query: str, tier: str | None = None, allow_llm: bool = False, allow_online: bool = False) -> dict:
    graph = load_graph()
    vitals = healer.sense_vitals()
    active_tier = tier or vitals.get("tier", "MOBILE_ARM64")
    plan = plan_for_tier(graph, active_tier)
    ctx = {"query": query, "tier": active_tier, "vitals": vitals, "plugin_outputs": {}}
    trace = []
    final = {}
    for nid in plan:
        node = graph["nodes"][nid]
        t0 = time.perf_counter()
        ok_step = True
        try:
            if nid == "dvarapala_guard":
                hits = chakra.scan_dlp(query)
                if hits:
                    return {"ok": False, "blocked_by": "dvarapala_guard", "dlp_hits": hits}
            elif nid == "chameleon_vitals":
                ctx["threads"] = vitals.get("recommended_threads", 1)
            elif nid == "hybrid_core":
                final = hybrid_shift.hybrid_ask(query, allow_llm=allow_llm, allow_online=allow_online)
            elif node.get("kind") == "plugin":
                pf = PLUGINS_DIR / f"{nid}.py"
                if pf.exists():
                    code = pf.read_text(encoding="utf-8") + f"\nprint(run({json.dumps(query)}))\n"
                    r = dvarapala.safe_exec_python(code, "")
                    ok_step = bool(r.get("ok"))
                    if ok_step:
                        ctx["plugin_outputs"][nid] = (r.get("stdout") or "").replace("SANDBOX_PASS", "").strip()
                else:
                    ok_step = False
        except Exception:
            ok_step = False
        ms = round((time.perf_counter() - t0) * 1000, 2)
        node["runs"] = int(node.get("runs", 0)) + 1
        if not ok_step:
            node["fails"] = int(node.get("fails", 0)) + 1
            if not node.get("critical") and node["runs"] >= 3 and (node["fails"] / node["runs"]) > 0.5:
                node["enabled"] = False
        prev_avg = float(node.get("avg_ms", 0.0))
        node["avg_ms"] = round((prev_avg * (node["runs"] - 1) + ms) / node["runs"], 2)
        trace.append({"node": nid, "ok": ok_step, "ms": ms})
    _atomic_write_json(GRAPH_PATH, graph)
    return {"ok": True, "tier": active_tier, "plan": plan, "trace": trace,
            "plugin_outputs": ctx["plugin_outputs"], "final": final}

def selftest() -> dict:
    # 1. Baseline DAG & tier pruning
    g = load_graph()
    ok_topo, order = toposort(g)
    esp_plan = plan_for_tier(g, "ESP32")
    arm_plan = plan_for_tier(g, "MOBILE_ARM64")

    # 2. Malicious plugin must be blocked by Dvarapala
    bad = propose_plugin("evil_rm", "import os\ndef run(q): return os.listdir('/')", "run('x')", "/")

    # 3. Cyclic edge must be blocked
    cyc = add_edge("hybrid_core", "dvarapala_guard")

    # 4. Safe plugin grafted -> executed in DAG -> cleanly removed
    safe_code = (
        "def run(q):\n"
        "    if q.lower().startswith('c2f:'):\n"
        "        c = float(q.split(':', 1)[1].strip())\n"
        "        return f'{c * 9 / 5 + 32:.1f}F'\n"
        "    return ''\n"
    )
    graft = propose_plugin("unit_c2f", safe_code, "run('c2f: 100')", "212.0F")
    dag_run = run_dag("c2f: 37", tier="MOBILE_ARM64", allow_llm=False, allow_online=False)
    cleaned = remove_node("unit_c2f")

    passed = (
        ok_topo and ("hybrid_core" not in esp_plan) and ("hybrid_core" in arm_plan)
        and (not bad.get("ok")) and ("sandbox_rejected" in bad.get("reason", ""))
        and (not cyc.get("ok")) and (cyc.get("reason") == "cycle_detected")
        and graft.get("ok") and dag_run.get("plugin_outputs", {}).get("unit_c2f") == "98.6F"
        and cleaned.get("ok")
    )
    return {
        "selftest_passed": passed,
        "esp32_pruned_plan": esp_plan,
        "arm64_plan": arm_plan,
        "evil_plugin_blocked": bad.get("reason"),
        "cycle_blocked": cyc.get("reason"),
        "safe_plugin_output": dag_run.get("plugin_outputs", {}).get("unit_c2f"),
        "cleaned_up": cleaned.get("ok"),
    }

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "show": print(json.dumps(load_graph(), indent=2))
    elif cmd == "run": print(json.dumps(run_dag(" ".join(sys.argv[2:]), allow_llm=False, allow_online=False), indent=2))
    else: print("Commands: selftest | show | run <query>")

if __name__ == "__main__": main()
