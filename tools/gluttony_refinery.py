#!/usr/bin/env python3
"""Tiny Rabbit : Nano v3.1 — Tier 2 Termux GLUTTONY Refinery & EvolutionGate."""
import hashlib, hmac, json, os, sys

FAT32_SAFE_MAX_BYTES = int(3.8 * 1024 * 1024 * 1024)
VALID_SOURCE_KINDS = {
    "OBSERVATION", "MATH_VERIFIED", "TESTIMONY", "TRADITIONAL_CLAIM", "UNCERTAIN"
}
PROMOTABLE_KINDS = {"OBSERVATION", "MATH_VERIFIED", "TESTIMONY", "TRADITIONAL_CLAIM"}

def check_fat32_size(num_bytes: int) -> bool:
    return 0 < num_bytes <= FAT32_SAFE_MAX_BYTES

def read_curiosity_queue(sd_root: str) -> list:
    path = os.path.join(sd_root, "vault", "boot_index", "curiosity_queue.txt")
    if not os.path.isfile(path):
        return []
    out, seen = [], set()
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line or "|" not in line:
                continue
            ts_str, query = line.split("|", 1)
            q = query.strip()
            if q and q not in seen:
                seen.add(q)
                out.append({"unix": int(ts_str) if ts_str.isdigit() else 0, "query": q})
    return out

def _canonical_bytes(pack_body: dict) -> bytes:
    return json.dumps(pack_body, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")

def sign_pack(pack_body: dict, secret_key: str) -> dict:
    payload = _canonical_bytes(pack_body)
    sha = hashlib.sha256(payload).hexdigest()
    sig = hmac.new(secret_key.encode("utf-8"), payload, hashlib.sha256).hexdigest()
    return {"body": pack_body, "sha256": sha, "hmac_sha256": sig}

def verify_pack_signature(signed_pack: dict, secret_key: str) -> bool:
    if not isinstance(signed_pack, dict) or "body" not in signed_pack:
        return False
    payload = _canonical_bytes(signed_pack["body"])
    exp_sha = hashlib.sha256(payload).hexdigest()
    exp_sig = hmac.new(secret_key.encode("utf-8"), payload, hashlib.sha256).hexdigest()
    return (hmac.compare_digest(signed_pack.get("sha256", ""), exp_sha) and
            hmac.compare_digest(signed_pack.get("hmac_sha256", ""), exp_sig))

def evolution_gate(signed_pack: dict, secret_key: str) -> tuple:
    if not verify_pack_signature(signed_pack, secret_key):
        return False, "SIGNATURE_INVALID"
    body = signed_pack["body"]
    records = body.get("records", [])
    if not isinstance(records, list) or len(records) == 0:
        return False, "EMPTY_PACK"
    seen_keys = set()
    for idx, rec in enumerate(records):
        key = str(rec.get("key", "")).strip()
        val = str(rec.get("value", "")).strip()
        kind = str(rec.get("source_kind", "")).strip()
        slot = rec.get("slot_1800_id", -1)
        if not key or not val or len(key) > 47 or len(val) > 480:
            return False, f"INVALID_KV_AT_{idx}"
        if not isinstance(slot, int) or not (1 <= slot <= 1800):
            return False, f"INVALID_SLOT_AT_{idx}"
        if kind not in VALID_SOURCE_KINDS:
            return False, f"UNKNOWN_SOURCE_KIND_AT_{idx}"
        if kind not in PROMOTABLE_KINDS:
            return False, f"UNCERTAIN_BLOCKED_AT_{idx}"
        lk = key.lower()
        if lk in seen_keys:
            return False, f"DUPLICATE_KEY_AT_{idx}"
        seen_keys.add(lk)
    return True, "GATE_PASSED"

def promote_pack(sd_root: str, signed_pack: dict, secret_key: str) -> tuple:
    ok, reason = evolution_gate(signed_pack, secret_key)
    if not ok:
        return False, reason
    inbox = os.path.join(sd_root, "inbox")
    os.makedirs(inbox, exist_ok=True)
    epoch = int(signed_pack["body"].get("target_epoch", 1))
    out_path = os.path.join(inbox, f"verified_pack_epoch_{epoch}.json")
    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(signed_pack, f, indent=2, ensure_ascii=False)
    return True, out_path

if __name__ == "__main__":
    root = sys.argv[1] if len(sys.argv) > 1 else "build/sim_sd"
    q = read_curiosity_queue(root)
    print(json.dumps({"sd_root": root, "curiosity_pending": len(q), "items": q[:10]}, indent=2))
