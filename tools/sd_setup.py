#!/usr/bin/env python3
import argparse, json, os, struct, time

SUPERBLOCK_MAGIC = 0x4D455255  # "MERU"
OWNER_LOCK_MAGIC = 0x414B4D33  # "AKM3"

DOMAINS_30 = [
    "core_architecture", "inference_engine", "token_generation", "speculative_decoding",
    "quantization", "kv_cache", "memory_bandwidth", "cpu_optimization",
    "gpu_npu_optimization", "android_termux_optimization", "rag", "cag",
    "mag_personal_memory", "episodic_memory", "semantic_memory", "procedural_memory",
    "knowledge_graph", "retrieval_reranking", "long_context_management", "reasoning",
    "planning_agents", "tool_use", "coding", "mathematics",
    "multimodal", "learning_distillation", "self_evaluation", "reliability_safety",
    "observability_benchmarking", "self_improvement_governance",
]

DIRS = [
    "gluttony_models", "exports", "inbox",
    "shilpa_genesis/ref_images_500", "shilpa_genesis/models_3d_cad",
    "shilpa_genesis/video_anim", "shilpa_genesis/audio_voice",
    "shilpa_genesis/kreeda_game_engine", "shilpa_genesis/sutra_skills",
    "vault/boot_index", "vault/experts", "vault/smriti", "vault/wal",
]

def crc32c(data: bytes, seed: int = 0) -> int:
    crc = (~seed) & 0xFFFFFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ (0x82F63B78 if (crc & 1) else 0)
    return (~crc) & 0xFFFFFFFF

def build_superblock(epoch: int = 1, unix_ts: int = 0) -> bytes:
    body = struct.pack("<7I", SUPERBLOCK_MAGIC, 301, epoch, 0, 0, unix_ts or int(time.time()), OWNER_LOCK_MAGIC)
    sb = body + struct.pack("<I", crc32c(body))
    assert len(sb) == 32
    return sb

def init_sd(root: str) -> dict:
    for d in DIRS:
        os.makedirs(os.path.join(root, d), exist_ok=True)
    sb = build_superblock()
    for name in ("superblock_a.bin", "superblock_b.bin"):
        with open(os.path.join(root, "vault/boot_index", name), "wb") as f:
            f.write(sb)
    for rel in ("vault/smriti/slab_00.bin", "vault/boot_index/curiosity_queue.txt"):
        p = os.path.join(root, rel)
        if not os.path.exists(p):
            open(p, "wb").close()
    slots = [{"id": i * 60 + n, "domain": d, "slot": f"{d}_{n:02d}", "status": "pending", "score": 0.0}
             for i, d in enumerate(DOMAINS_30) for n in range(1, 61)]
    with open(os.path.join(root, "vault/boot_index/1800_point_registry.json"), "w", encoding="utf-8") as f:
        json.dump({"version": "3.1", "total_slots": len(slots), "slots": slots}, f)
    return {"root": os.path.abspath(root), "dirs": len(DIRS), "superblock_bytes": len(sb), "registry_slots": len(slots)}

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("target")
    print(json.dumps(init_sd(ap.parse_args().target), indent=2))
