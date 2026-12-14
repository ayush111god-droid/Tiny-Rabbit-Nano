# Tiny Rabbit : Nano v3.1 — 30-Milestone Master Roadmap (M00–M29)

## Track 1: Core OS & Cluster Foundation (DONE)
- [x] M00: Termux toolchain & private GitHub repo
- [x] M01: Config, SUTRA-VM math, SHUDDHI-PIPE, 2048-bit HDC
- [x] M02: TinyLZ4, CHAKRA-FS v3 SlabVault, TinyRabbitEngine, Termux CLI, CI
- [x] M03: 3.9 KB Offline Web UI, ESP32-CAM firmware, PlatformIO, Wiring Guide
- [x] M04: 921.6K COBS+CRC16 Cluster Bus, VC-02 parser, Board B & C firmware
- [x] M05: Termux GLUTTONY Refinery, PRAMANA EvolutionGate, HMAC-SHA256 signing

## Track 2: Tier-1 On-Chip Neural Engine (ESP32-CAM 4 MB PSRAM)
- [x] M06: Binary Model Format (TRM1) & Streaming SD-to-PSRAM Weight Loader
- [x] M07: Zero-Malloc Byte-Level BPE Tokenizer (UTF-8 / Hinglish safe)
- [x] M08: Quantized Math Kernels (RMSNorm, RoPE, SwiGLU, INT8/Q4/1.58-bit)
- [x] M09: Multi-Head / GQA Attention & Fixed-Ring KV-Cache
- [ ] M10: Complete Transformer Forward Pass & Sampler (temp, top-p, rep-penalty)
- [ ] M11: Gear-3 Integration in tr_engine.hpp + Real Trained Micro-Model Smoke Test

## Track 3: Tier-2 Heavyweight LLM & INDIC-RK Refinery (Termux)
- [ ] M12: llama.cpp Termux Bridge & 6 Local GGUF Teacher Discovery
- [ ] M13: Autonomous Curiosity Worker (drains curiosity_queue.txt)
- [ ] M14: INDIC-RK 12-Operator Suite Part 1 (knowledge, reasoning, memory, process, language, graph)
- [ ] M15: INDIC-RK 12-Operator Suite Part 2 (causal, math, multilingual, optimization, classification, geometry)
- [ ] M16: Multi-Teacher Critique & TRUTH-DIFF Arbiter
- [ ] M17: C++ /inbox Signed Pack Ingester (Epoch bump + KALACHAKRA rollback)

## Track 4: Vision, Ontology & SHILPA-GENESIS
- [ ] M18: On-Demand OV2640 Wake/Snap/Sleep Driver & Web UI Snapshot
- [ ] M19: Compact 1,800-Point Ontology Index (< 350 KB lookup table)
- [ ] M20: SHILPA-GENESIS Deterministic Compilers (SVG/BMP + WAV/Tone)
- [ ] M21: Hot-Reloadable .sutra Skill Macro Loader from SD

## Track 5: Physical 3-Board Hardware Bring-Up
- [ ] M22: 64 GB FAT32 SD Provisioning + Board A (ESP32-CAM) First Physical Flash
- [ ] M23: Board B + Board C Flash & 921.6K UART 10K-Packet Hardware Stress Test
- [ ] M24: VC-02 Offline Voice Physical Wiring & Live ROBOT_STOP Safety Test
- [ ] M25: External SPI Chip Identification Gate (3.3V vs 1.8V check)

## Track 6: Hardening, Crypto & v1.0 Freeze
- [ ] M26: Ed25519 Public-Key Verification on ESP32 (replacing HMAC)
- [ ] M27: Dual-Partition A/B OTA & Watchdog Auto-Rollback
- [ ] M28: Adversarial Power-Cut, Bit-Rot & SRAM Watermark Fuzzing
- [ ] M29: 24-Hour Hardware Burn-In Benchmark & v1.0.0 Release Tag
