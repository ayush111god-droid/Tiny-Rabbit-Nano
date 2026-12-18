#include <cstdio>
#include <cmath>
#include "domains/05_quantization/parts/d05_quant_c2.hpp"
using namespace tr::d05;

int main() {
  int pass = 0;
  QuantTensorHeader h{}; h.rows=256; h.cols=256; h.fmt=u8(QuantFormat::TERNARY_B3); h.group_sz=32;
  if (sizeof(QuantTensorHeader) == 32u && validate_quant_header(h)) ++pass;

  u64 b3 = quant_tensor_bytes(QuantFormat::TERNARY_B3, 1000u, 32u);
  if (b3 == 328u && quant_compression_ratio(4000u, b3) > 12.f) ++pass;

  const u8 raw[4] = {1, 2, 3, 4};
  if (quant_crc32(raw, 4u) == 0xB63CFBCDu) ++pass;

  float kv[16], dec[16]; for (int i=0;i<16;++i) kv[i] = float(i - 8) * 0.2f;
  auto qkv = quantize_kv_i8(kv); dequantize_kv_i8(qkv, dec);
  if (std::fabs(dec[15] - kv[15]) < 0.02f && std::fabs(quant_zero_drift(kv, dec, 16u)) < 0.02f) ++pass;

  i8 ld[4]{}; float lsc = quantize_lora_delta_i8(kv, ld, 4u);
  if (lsc > 0.f && std::fabs(dequant_bias_add(10, 0.5f, 0.2f, 1.5f) - 2.5f) < 1e-4f) ++pass;

  QuantCalibStats st; st.observe(-3.f); st.observe(2.f);
  if (st.absmax == 3.f && st.n == 2u && esp32_psram_fits(1048576u) && !esp32_psram_fits(4194304u)) ++pass;

  i8 w32[32]{}; w32[0]=1; w32[5]=-1; w32[31]=1;
  if (popcount_u32(build_nonzero_mask32(w32)) == 3u) ++pass;

  if (quant_fallback_fmt(QuantFormat::TERNARY_B3, 10.f, 15.f) == QuantFormat::INT4_SYM &&
      quant_fallback_fmt(QuantFormat::INT4_SYM, 10.f, 15.f) == QuantFormat::INT8 &&
      align_up_32(33u) == 64u) ++pass;

  float lut[16]; for (int i=0;i<16;++i) lut[i] = float(i);
  const u8 nibs[2] = {0x21u, 0x43u};
  if (std::fabs(int4_lut_dequant_sum(nibs, 2u, lut) - 10.f) < 1e-4f &&
      check_quant_health(true, true, true, 22.f, 15.f) == QuantHealth::OK &&
      check_quant_health(true, false, true, 22.f, 15.f) == QuantHealth::CRC_FAIL) ++pass;

  if (domain05_full_lock() == 60u) ++pass;

  std::printf("Phase 015 (D05-C) tests: %d/10 passed\n", pass);
  return (pass == 10) ? 0 : 1;
}
