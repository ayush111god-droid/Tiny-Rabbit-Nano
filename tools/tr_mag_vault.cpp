#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "hardware/crypto_sha256.hpp"
#include "hardware/crypto_aes256_ctr.hpp"
static bool read_all(const char* p, std::vector<uint8_t>& out) {
  FILE* f = std::fopen(p, "rb"); if (!f) return false;
  std::fseek(f, 0, SEEK_END); long sz = std::ftell(f); std::fseek(f, 0, SEEK_SET);
  if (sz < 0) { std::fclose(f); return false; }
  out.resize(size_t(sz));
  bool ok = (sz == 0) || (std::fread(out.data(), 1, size_t(sz), f) == size_t(sz));
  std::fclose(f); return ok;
}
static bool write_all(const char* p, const uint8_t* d, size_t n) {
  FILE* f = std::fopen(p, "wb"); if (!f) return false;
  bool ok = (std::fwrite(d, 1, n, f) == n); std::fclose(f); return ok;
}
static std::array<uint8_t,32> derive_key(const char* pass) {
  return tr::crypto::sha256(reinterpret_cast<const uint8_t*>(pass), std::strlen(pass));
}
static std::array<uint8_t,32> auth_tag(const std::array<uint8_t,32>& key, const uint8_t iv[16], const uint8_t* pt, size_t len) {
  std::vector<uint8_t> buf; buf.reserve(48 + len);
  buf.insert(buf.end(), key.begin(), key.end()); buf.insert(buf.end(), iv, iv + 16);
  buf.insert(buf.end(), pt, pt + len);
  return tr::crypto::sha256(buf.data(), buf.size());
}
int main(int argc, char** argv) {
  if (argc < 4) { std::puts("Usage: tr_mag_vault put <pass> <file> <text> | get <pass> <file>"); return 1; }
  std::string cmd = argv[1]; auto key = derive_key(argv[2]); const char* file = argv[3];
  if (cmd == "put" && argc >= 5) {
    const uint8_t* pt = reinterpret_cast<const uint8_t*>(argv[4]); uint32_t len = uint32_t(std::strlen(argv[4]));
    uint8_t iv[16]{}; FILE* ur = std::fopen("/dev/urandom", "rb");
    if (ur) { (void)std::fread(iv, 1, 16, ur); std::fclose(ur); }
    else { auto d = tr::crypto::sha256(pt, len); std::memcpy(iv, d.data(), 16); }
    auto tag = auth_tag(key, iv, pt, len);
    std::vector<uint8_t> ct(pt, pt + len); tr::crypto::aes256_ctr_xcrypt(key.data(), iv, ct.data(), ct.size());
    std::vector<uint8_t> blob; blob.insert(blob.end(), {'T','M','A','G'}); blob.insert(blob.end(), iv, iv + 16);
    uint8_t lb[4]={uint8_t(len),uint8_t(len>>8),uint8_t(len>>16),uint8_t(len>>24)};
    blob.insert(blob.end(), lb, lb + 4); blob.insert(blob.end(), ct.begin(), ct.end()); blob.insert(blob.end(), tag.begin(), tag.end());
    if (!write_all(file, blob.data(), blob.size())) { std::puts("WRITE_FAIL"); return 2; }
    std::printf("MAG_SEALED bytes=%zu file=%s\n", blob.size(), file); return 0;
  }
  if (cmd == "get") {
    std::vector<uint8_t> blob;
    if (!read_all(file, blob) || blob.size() < 56 || std::memcmp(blob.data(), "TMAG", 4) != 0) { std::puts("MAG_INVALID_FILE"); return 3; }
    const uint8_t* iv = blob.data() + 4;
    uint32_t len = uint32_t(blob[20])|(uint32_t(blob[21])<<8)|(uint32_t(blob[22])<<16)|(uint32_t(blob[23])<<24);
    if (blob.size() != 24 + size_t(len) + 32) { std::puts("MAG_CORRUPT_LEN"); return 4; }
    std::vector<uint8_t> pt(blob.data() + 24, blob.data() + 24 + len);
    tr::crypto::aes256_ctr_xcrypt(key.data(), iv, pt.data(), pt.size());
    auto expected = auth_tag(key, iv, pt.data(), pt.size()); const uint8_t* got = blob.data() + 24 + len;
    uint8_t diff = 0; for (int i=0;i<32;++i) diff |= (expected[i] ^ got[i]);
    if (diff != 0) { std::puts("MAG_AUTH_FAIL"); return 5; }
    std::printf("%.*s\n", int(len), reinterpret_cast<const char*>(pt.data())); return 0;
  }
  return 1;
}
