#!/usr/bin/env python3
import json,pathlib as P
CATS={
 "gguf_weight":["parse_v2","parse_v3","dequant_f32","dequant_f16","dequant_q4_0","dequant_q8_0","dequant_q4_k","absmean_b158","pack_base3","unpack_base3","bitlinear_mv","cosine_sim","sqnr_db","sparsity_calc","tensor_bounds","weight_fuse","isotope_verify","donor_purge"],
 "ancient_filter":["panini_sutra","anuvritti_dedup","apavada_simhash","pingala_entropy","navya_pramana","catuskoti_tag","katapayadi_hash","aryabhata_num","madhava_sqnr","sulba_ast","melakarta_dom","titans_surprise","ghanapatha_crc","kalachakra_ts","chanakya_sec","vajra_route","stopword_strip","triple_extract"],
 "code_adapt":["py_ast_scan","cpp_sig_scan","license_check","plugin_tok","plugin_quant","plugin_seq","plugin_ret","plugin_tool","clang_gate","auto_rollback","diff_patch","symbol_count","dep_audit","header_guard","unsafe_c_scan","dead_code_find","bench_runner","slot_alloc"],
 "crypto_sec":["sha256_hash","aes256_ctr","aes256_block","crc32_seal","crc16_ccitt","hmac_verify","key_zeroize","secret_scan","owner_lock","ota_verify","sandbox_gas","wal_checksum","nonce_gen","const_time_eq","salt_mix","cert_pin","mag_encrypt","mag_decrypt"],
 "binary_pack":["chakra_hdr32","slab_seek","lz4_frame","zlib_pack","varint_enc","varint_dec","cobs_enc","cobs_dec","rle_zero","bloom_add","bloom_test","hdc_2048","hdc_hamming","popcnt_fast","bit_rank","bit_unrank","hex_dump","endian_swap"],
 "math_symbolic":["vedic_mul","heron_sqrt","bakhshali_rsqrt","madhava_sin","madhava_cos","madhava_atan","kuttaka_gcd","chakravala","mod_inv","crt_pack","fixed_q16","matrix_add","dot_prod","l1_norm","l2_norm","softmax_int","rmsnorm_fast","prime_sieve"],
 "memory_vault":["smriti_put","smriti_get","mag_put","mag_get","episodic_log","semantic_link","proc_skill","curiosity_add","wal_append","wal_replay","golden_seed","mitosis_clone","loci_route","decay_prune","salience_rank","graph_walk","fts_search","vault_compact"],
 "online_harvest":["gh_clone","gh_api_meta","hf_gguf_hunt","hf_range_dl","reddit_json","arxiv_abs","wiki_summary","rss_fetch","html_strip","robots_check","rate_limit","etag_cache","sha_resume","inbox_watch","archive_unpack","url_sanitize","json_stream","jsonl_merge"],
 "esp32_hw":["uart_921k","vc02_115k","vc02_sniff","sd_mmc_1bit","psram_pool","gpio_guard","pwm_drive","i2c_scan","spi_lock","tmr_vote","watchdog_hb","en_rst_pulse","triguna_sleep","rtc_sync","ap_webui","ota_ab_swap","brownout_chk","cam_pwdn"],
 "multimodal":["bmp_strip","svg_emit","girih_tile","talamana_grid","stl_mesh","glb_pack","sdf_normal","wav_emit","adpcm_4bit","raga_synth","diphone_join","lipi_ocr","kreeda_tile","raycast_25d","lut_grade","sprite_pack","frame_xor","ui_schema"],
 "self_evolve":["map_elites","ablation_test","self_play","ars_magna","socratic_chk","red_team_run","fuzz_input","oom_guard","regress_suite","score_delta","e1801_host","e1802_gluttony","e1803_code","e1804_crusher","manifest_sync","cli_dispatch","report_emit","git_sync"],
 "mobile_sys":["cpu_probe","ram_probe","disk_probe","temp_probe","thermal_pause","nice_19","thread_scale","ctx_scale","storage_mode","llama_srv_boot","llama_srv_stop","proc_reap","termux_perm","battery_chk","ram_settle","log_rotate","env_check","health_ping"]}
tools=[]; tid=1
for cat,names in CATS.items():
 for n in names: tools.append({"id":f"T{tid:03d}","cat":cat,"name":f"{cat}.{n}"}); tid+=1
P.Path("vault").mkdir(exist_ok=True); P.Path("hardware").mkdir(exist_ok=True)
P.Path("vault/tools_216.json").write_text(json.dumps({"total":len(tools),"categories":len(CATS),"tools":tools},indent=2))
P.Path("hardware/tr_tool_hub_216.hpp").write_text(f"#pragma once\n#include <cstdint>\nnamespace tr::tools{{\ninline constexpr uint32_t kTotalTools={len(tools)};\ninline constexpr uint32_t kCategories={len(CATS)};\ninline bool tool_hub_check(){{return kTotalTools>=216 && kCategories==12;}}\n}}\n")
print(json.dumps({"total_tools":len(tools),"categories":len(CATS)}))
