#!/usr/bin/env python3
"""GLUTTONY — Phase 5: Precision Refinery & Hybrid Knowledge Graph (SQLite FTS5 + SimHash + Slab)"""
import hashlib, json, math, re, sqlite3, sys, time, zlib
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra

ATOMS_IN = ROOT / "vault" / "consumed" / "atoms.jsonl"
SMRITI_DIR = ROOT / "vault" / "smriti"
DB_PATH = SMRITI_DIR / "knowledge.db"
SLAB_PATH = SMRITI_DIR / "refined_slab.zbin"

def _shannon_entropy(s: str) -> float:
    if not s: return 0.0
    n, cnt = len(s), Counter(s)
    return -sum((c / n) * math.log2(c / n) for c in cnt.values())

def _simhash64(text: str) -> int:
    toks = re.findall(r"[a-zA-Z0-9_]{3,}", text.lower())
    if not toks: return 0
    v = [0] * 64
    for t in toks[:300]:
        h = int(hashlib.md5(t.encode("utf-8")).hexdigest()[:16], 16)
        for i in range(64): v[i] += 1 if ((h >> i) & 1) else -1
    out = 0
    for i in range(64):
        if v[i] > 0: out |= (1 << i)
    return out

def _extract_entities(content: str) -> list:
    ents = set()
    for m in re.findall(r"\b(?:def|class)\s+([a-zA-Z_][a-zA-Z0-9_]{2,})", content): ents.add(m.lower())
    for m in re.findall(r"\b([a-zA-Z0-9_-]+\.(?:gguf|py|cpp|hpp|ino|pdf))\b", content): ents.add(m.lower())
    for m in re.findall(r"\b(GGUF|ELF|AES-256|SHA-256|HMAC|SSRF|DLP|COBS|CRC-16|ESP32|SUDARSHAN|GLUTTONY)\b", content, re.I): ents.add(m.lower())
    return sorted(ents)[:20]

def _init_db(conn: sqlite3.Connection):
    conn.executescript("""
        CREATE TABLE IF NOT EXISTS atoms (sha TEXT PRIMARY KEY, simhash TEXT, kind TEXT, source TEXT, content TEXT, meta TEXT, ts INTEGER);
        CREATE VIRTUAL TABLE IF NOT EXISTS atoms_fts USING fts5(sha UNINDEXED, kind, source, content, tokenize='porter unicode61');
        CREATE TABLE IF NOT EXISTS edges (src TEXT, entity TEXT, rel TEXT, PRIMARY KEY (src, entity, rel));
        CREATE INDEX IF NOT EXISTS idx_edges_entity ON edges(entity);
    """)

def refine() -> dict:
    t0 = time.perf_counter(); SMRITI_DIR.mkdir(parents=True, exist_ok=True)
    if not ATOMS_IN.exists(): return {"error": "no_consumed_atoms_yet"}
    conn = sqlite3.connect(str(DB_PATH)); _init_db(conn)
    existing_shas = {r[0] for r in conn.execute("SELECT sha FROM atoms")}
    existing_sims = [int(r[0], 16) for r in conn.execute("SELECT simhash FROM atoms") if r[0]]
    added = skipped_dup = skipped_noise = skipped_dlp = 0
    for ln in ATOMS_IN.read_text(encoding="utf-8").splitlines():
        if not ln.strip(): continue
        rec = json.loads(ln); sha, content = rec["sha"], rec.get("content", "")
        if sha in existing_shas: skipped_dup += 1; continue
        if len(content) < 30 or _shannon_entropy(content) < 2.2: skipped_noise += 1; continue
        if chakra.scan_dlp(content): skipped_dlp += 1; continue
        sh = _simhash64(content)
        if any((sh ^ prev).bit_count() <= 4 for prev in existing_sims): skipped_dup += 1; continue
        existing_shas.add(sha); existing_sims.append(sh)
        conn.execute("INSERT OR IGNORE INTO atoms VALUES (?,?,?,?,?,?,?)",
                     (sha, f"{sh:016x}", rec["kind"], rec["source"], content, json.dumps(rec.get("meta", {})), rec.get("ts", 0)))
        conn.execute("INSERT INTO atoms_fts VALUES (?,?,?,?)", (sha, rec["kind"], rec["source"], content))
        for ent in _extract_entities(content):
            conn.execute("INSERT OR IGNORE INTO edges VALUES (?,?,?)", (rec["source"], ent, "mentions"))
        added += 1
    conn.commit()
    rows = conn.execute("SELECT sha, kind, source, content FROM atoms").fetchall()
    raw = "\n".join(json.dumps({"sha":r[0],"kind":r[1],"source":r[2],"content":r[3]}, ensure_ascii=False) for r in rows).encode("utf-8")
    packed = zlib.compress(raw, level=9); SLAB_PATH.write_bytes(packed)
    ratio = round(len(raw) / max(1, len(packed)), 2)
    edges = conn.execute("SELECT COUNT(*) FROM edges").fetchone()[0]; conn.close()
    chakra.audit_log("GLUTTONY_REFINE", {"added": added, "total_atoms": len(rows), "edges": edges, "ratio": ratio})
    return {"added": added, "skipped_dup": skipped_dup, "skipped_noise": skipped_noise, "skipped_dlp": skipped_dlp,
            "total_refined_atoms": len(rows), "total_graph_edges": edges,
            "raw_kb": round(len(raw)/1024, 2), "slab_kb": round(len(packed)/1024, 2),
            "compression_x": ratio, "ms": round((time.perf_counter()-t0)*1000, 2)}

def query(text: str, limit: int = 5) -> dict:
    t0 = time.perf_counter()
    if not DB_PATH.exists(): return {"hits": [], "ms": 0.0}
    toks = re.findall(r"[a-zA-Z0-9_]{2,}", text)[:8]
    if not toks: return {"hits": [], "ms": 0.0}
    conn = sqlite3.connect(str(DB_PATH))
    rows = conn.execute("SELECT sha, kind, source, snippet(atoms_fts,3,'[',']','...',18), bm25(atoms_fts) FROM atoms_fts WHERE atoms_fts MATCH ? ORDER BY bm25(atoms_fts) LIMIT ?",
                        (" OR ".join(f'"{t}"' for t in toks), int(limit))).fetchall()
    conn.close()
    return {"query": text, "ms": round((time.perf_counter()-t0)*1000, 2),
            "hits": [{"sha":r[0],"kind":r[1],"source":r[2],"snippet":r[3],"score":round(r[4],4)} for r in rows]}

def graph_lookup(entity: str) -> dict:
    if not DB_PATH.exists(): return {"entity": entity, "links": []}
    conn = sqlite3.connect(str(DB_PATH))
    rows = conn.execute("SELECT src, entity, rel FROM edges WHERE entity LIKE ? LIMIT 25", (f"%{entity.lower()}%",)).fetchall()
    conn.close()
    return {"entity": entity, "count": len(rows), "links": [{"source":r[0],"entity":r[1],"rel":r[2]} for r in rows]}

def selftest() -> dict:
    r = refine(); q = query("sudarshan quarantine vitals"); g = graph_lookup("healer")
    passed = ("error" not in r and r["total_refined_atoms"] > 0 and len(q["hits"]) > 0 and q["ms"] < 50.0 and r["compression_x"] >= 1.5)
    return {"selftest_passed": passed, "refined": r["total_refined_atoms"], "edges": r["total_graph_edges"],
            "compression_x": r["compression_x"], "query_hits": len(q["hits"]), "query_ms": q["ms"], "graph_links": g["count"]}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "refine": print(json.dumps(refine(), indent=2))
    elif cmd == "query": print(json.dumps(query(" ".join(sys.argv[2:])), indent=2))
    elif cmd == "graph": print(json.dumps(graph_lookup(sys.argv[2] if len(sys.argv)>2 else ""), indent=2))
    elif cmd == "selftest": print(json.dumps(selftest(), indent=2))
    else: print("Commands: refine | query <text> | graph <entity> | selftest")

if __name__ == "__main__": main()
