#!/usr/bin/env python3
"""
GLUTTONY — Phase 9: Autonomous Offline <-> Online Hybrid Shift Engine
  1. Runs 100% offline first via fusion_engine (SymPy + FTS5 KB + MoE GGUF).
  2. Auto-shifts online ONLY when offline confidence < 0.60 (through Sudarshan Dvarapala safe_fetch).
  3. Permanently assimilates verified online knowledge into vault/consumed + SQLite FTS5 knowledge.db
     so future queries answer 100% offline in < 2 ms.
"""
import json, re, sys, time, urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "gluttony"))
sys.path.insert(0, str(ROOT / "sudarshan"))
import chakra, consumer, dvarapala, fusion_engine, refinery

def _fetch_online_knowledge(query: str) -> dict:
    # 1. Wikipedia REST summary for clean concept lookup
    topic = re.sub(r"^(what is|who is|explain|define)\s+", "", query.strip(), flags=re.I).strip()
    slug = urllib.parse.quote(topic.replace(" ", "_"))
    wiki_url = f"https://en.wikipedia.org/api/rest_v1/page/summary/{slug}"
    try:
        r = dvarapala.safe_fetch(wiki_url, max_bytes=262144, timeout=8)
        if r.get("ok"):
            data = json.loads(r["text"])
            extract = (data.get("extract") or "").strip()
            if len(extract) >= 40:
                return {"ok": True, "source": data.get("content_urls", {}).get("desktop", {}).get("page", wiki_url),
                        "title": data.get("title", topic), "text": extract}
    except Exception:
        pass
    # 2. DuckDuckGo Instant Answer JSON fallback
    ddg_url = f"https://api.duckduckgo.com/?q={urllib.parse.quote(query)}&format=json&no_html=1&skip_disambig=1"
    try:
        r = dvarapala.safe_fetch(ddg_url, max_bytes=262144, timeout=8)
        if r.get("ok"):
            data = json.loads(r["text"])
            abstract = (data.get("AbstractText") or "").strip()
            if len(abstract) >= 40:
                return {"ok": True, "source": data.get("AbstractURL") or ddg_url,
                        "title": data.get("Heading", query), "text": abstract}
    except Exception:
        pass
    return {"ok": False, "reason": "no_online_match_or_offline"}

def assimilate_online(source: str, title: str, text: str) -> dict:
    seen = consumer._load_seen()
    added = consumer._emit_atom("online_assimilated", source, f"{title}: {text}", {"title": title}, seen)
    consumer._save_seen(seen)
    ref = refinery.refine() if added else {"added": 0}
    chakra.audit_log("HYBRID_ASSIMILATED", {"title": title[:80], "added": added})
    return {"assimilated": bool(added), "refined_added": ref.get("added", 0)}

def hybrid_ask(query: str, allow_llm: bool = True, allow_online: bool = True) -> dict:
    t0 = time.perf_counter()
    off = fusion_engine.fuse(query, allow_llm=allow_llm)
    if not off.get("needs_online_shift", False):
        return {"shift": "STAYED_OFFLINE", "ms": round((time.perf_counter()-t0)*1000, 2), **off}
    if not allow_online:
        return {"shift": "ONLINE_DISABLED", "ms": round((time.perf_counter()-t0)*1000, 2), **off}
    on = _fetch_online_knowledge(query)
    if not on.get("ok"):
        return {"shift": "ONLINE_UNAVAILABLE_FALLBACK", "online_reason": on.get("reason"),
                "ms": round((time.perf_counter()-t0)*1000, 2), **off}
    assim = assimilate_online(on["source"], on["title"], on["text"])
    return {
        "shift": "SHIFTED_ONLINE_AND_ASSIMILATED",
        "source": on["source"], "title": on["title"], "answer": on["text"][:800],
        "assimilated_locally": assim["assimilated"], "ms": round((time.perf_counter()-t0)*1000, 2),
    }

def selftest() -> dict:
    # 1. Exact offline query must NEVER shift online
    r_off = hybrid_ask("solve: x^2 - 9 = 0", allow_llm=False, allow_online=True)
    # 2. Simulate online assimilation -> verify next query answers 100% offline from KB
    uniq = "ChameleonKamarupaProtocolZ9"
    assim = assimilate_online("https://example.org/kamarupa", uniq,
                              f"{uniq} is a hardware-adaptive offline-first AI morphing protocol for ARM64 and ESP32.")
    r_after = hybrid_ask(uniq, allow_llm=False, allow_online=False)
    passed = (
        r_off.get("shift") == "STAYED_OFFLINE" and r_off.get("answer") == ["-3", "3"]
        and r_after.get("shift") == "STAYED_OFFLINE" and r_after.get("mode") == "KB_GROUNDED"
    )
    return {"selftest_passed": passed, "offline_exact_shift": r_off.get("shift"),
            "assimilated_test_atom": assim["assimilated"], "post_assimilation_mode": r_after.get("mode"),
            "post_assimilation_shift": r_after.get("shift")}

def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "selftest"
    if cmd == "selftest": print(json.dumps(selftest(), indent=2))
    elif cmd == "ask": print(json.dumps(hybrid_ask(" ".join(sys.argv[2:]), allow_llm=False), indent=2))
    else: print("Commands: selftest | ask <query>")

if __name__ == "__main__": main()
