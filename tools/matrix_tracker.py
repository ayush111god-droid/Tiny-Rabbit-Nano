#!/usr/bin/env python3
"""Living 1,800+ Capability Matrix Tracker (30 domains x 60 base slots + evolution)."""
import json, os, time

DOMAINS = [
    "core_architecture", "inference_engine", "token_generation",
    "speculative_decoding", "quantization", "kv_cache",
    "memory_bandwidth", "cpu_optimization", "gpu_npu_optimization",
    "android_termux_optimization", "rag", "cag",
    "mag_personal_memory", "episodic_memory", "semantic_memory",
    "procedural_memory", "knowledge_graph", "retrieval_reranking",
    "long_context_management", "reasoning", "planning_agents",
    "tool_use", "coding", "mathematics",
    "multimodal_ubrl", "learning_distillation", "self_evaluation",
    "reliability_safety", "observability_benchmarking", "self_improvement_governance",
]
REQUIRED_EVIDENCE = ("impl_file", "test_file", "benchmark", "failure_mode", "rollback_path", "evidence")

class LivingMatrix:
    def __init__(self, path):
        self.path = path
        self.data = {"base_slots": 1800, "domains": DOMAINS, "verified": {}, "evolved": {}}
        if os.path.exists(path):
            with open(path, "r") as f:
                self.data = json.load(f)

    def _validate(self, meta):
        for k in REQUIRED_EVIDENCE:
            if not isinstance(meta.get(k), str) or not meta[k].strip():
                raise ValueError(f"Missing required evidence field: {k}")

    def mark_verified(self, domain, slot_num, meta):
        if domain not in DOMAINS:
            raise ValueError(f"Unknown domain: {domain}")
        if not (1 <= slot_num <= 60):
            raise ValueError("Base slot must be 1..60; use evolve_slot() for 1801+")
        self._validate(meta)
        key = f"{domain}:{slot_num:02d}"
        self.data["verified"][key] = {**meta, "status": "VERIFIED", "ts": int(time.time())}
        self.save()
        return key

    def evolve_slot(self, domain, title, meta):
        if domain not in DOMAINS or not title.strip():
            raise ValueError("Invalid domain or empty title")
        self._validate(meta)
        next_id = 1801 + len(self.data["evolved"])
        key = f"E{next_id}:{domain}"
        self.data["evolved"][key] = {"title": title, **meta, "status": "EVOLVED", "ts": int(time.time())}
        self.save()
        return key

    def summary(self):
        return {
            "domains": len(DOMAINS),
            "base_capacity": len(DOMAINS) * 60,
            "has_mag_60": "mag_personal_memory" in DOMAINS,
            "verified_base": len(self.data["verified"]),
            "evolved_beyond_1800": len(self.data["evolved"]),
        }

    def save(self):
        os.makedirs(os.path.dirname(self.path) or ".", exist_ok=True)
        with open(self.path, "w") as f:
            json.dump(self.data, f, indent=2, sort_keys=True)
