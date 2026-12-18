#!/usr/bin/env python3
"""Scaffold 30 domain folders (60 parts each = 1,800) + Layer-2 Ancient Refinery link."""
import json, os

DOMAINS = [
    ("01_core_architecture", "Core Architecture", "optimization+process"),
    ("02_inference_engine", "Inference Engine", "math+optimization"),
    ("03_token_generation", "Token Generation", "language+multilingual"),
    ("04_speculative_decoding", "Speculative Decoding", "optimization+reasoning"),
    ("05_quantization", "Quantization", "math+optimization"),
    ("06_kv_cache", "KV-Cache", "memory+optimization"),
    ("07_memory_bandwidth", "Memory Bandwidth", "memory+optimization"),
    ("08_cpu_optimization", "CPU Optimization", "math+optimization"),
    ("09_gpu_npu_optimization", "GPU/NPU Optimization", "math+optimization"),
    ("10_android_termux_optimization", "Android/Termux Optimization", "process+optimization"),
    ("11_rag", "RAG", "knowledge+memory"),
    ("12_cag", "CAG", "knowledge+memory"),
    ("13_mag_personal_memory", "MAG / Personal Memory", "memory+knowledge"),
    ("14_episodic_memory", "Episodic Memory", "memory+causal"),
    ("15_semantic_memory", "Semantic Memory", "knowledge+graph"),
    ("16_procedural_memory", "Procedural Memory", "process+language"),
    ("17_knowledge_graph", "Knowledge Graph", "graph+causal"),
    ("18_retrieval_reranking", "Retrieval & Reranking", "classification+graph"),
    ("19_long_context_management", "Long-Context Management", "memory+process"),
    ("20_reasoning", "Reasoning", "reasoning+causal"),
    ("21_planning_agents", "Planning & Agents", "process+reasoning"),
    ("22_tool_use", "Tool Use", "process+language"),
    ("23_coding", "Coding", "language+reasoning"),
    ("24_mathematics", "Mathematics", "math+geometry"),
    ("25_multimodal_ubrl", "Multimodal (UBRL + SHILPA)", "geometry+classification"),
    ("26_learning_distillation", "Learning & Distillation (GLUTTONY)", "optimization+knowledge"),
    ("27_self_evaluation", "Self-Evaluation (PRAMANA)", "reasoning+classification"),
    ("28_reliability_safety", "Reliability & Safety (VAJRA)", "process+causal"),
    ("29_observability_benchmarking", "Observability & Benchmarking", "process+math"),
    ("30_self_improvement_governance", "Self-Improvement & Governance", "reasoning+process"),
]

def build_scaffold(root="."):
    for idx, (slug, title, ref_chambers) in enumerate(DOMAINS, 1):
        ddir = os.path.join(root, "domains", slug)
        os.makedirs(os.path.join(ddir, "parts"), exist_ok=True)
        mpath = os.path.join(ddir, "manifest.json")
        if not os.path.exists(mpath):
            parts = [{
                "part_id": f"D{idx:02d}P{p:02d}",
                "slot": p,
                "name": f"{title} Part {p:02d}",
                "status": "PLANNED",
                "part_file": "", "test_file": "", "benchmark": "",
                "failure_mode": "", "rollback_path": "", "evidence": "",
            } for p in range(1, 61)]
            manifest = {
                "domain_index": idx, "slug": slug, "title": title,
                "base_part_count": 60, "refinery_chambers": ref_chambers,
                "parts": parts, "evolved_parts": [],
            }
            with open(mpath, "w") as f:
                json.dump(manifest, f, indent=2)

    rdir = os.path.join(root, "refinery")
    os.makedirs(rdir, exist_ok=True)
    rpath = os.path.join(rdir, "link_manifest.json")
    if not os.path.exists(rpath):
        link = {
            "layer": "Layer 2 — Ancient Indian GLUTTONY Refinery (P0001-P1800)",
            "total_principles": 1800,
            "chambers": {
                "knowledge": 565, "reasoning": 356, "memory": 176, "process": 156,
                "language": 140, "graph": 100, "causal": 91, "math": 66,
                "multilingual": 49, "optimization": 39, "classification": 37, "geometry": 25
            },
            "linked_domains": [slug for slug, _, _ in DOMAINS],
        }
        with open(rpath, "w") as f:
            json.dump(link, f, indent=2)

if __name__ == "__main__":
    build_scaffold(".")
    print("Scaffolded 30 domains x 60 parts (1,800) + Layer-2 Refinery link.")
