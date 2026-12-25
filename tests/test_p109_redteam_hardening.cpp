#include <cassert>
#include <cstdio>
#include <cstring>
#include "hardware/crypto_sha256.hpp"
#include "hardware/crypto_aes256_ctr.hpp"
#include "hardware/hw05_cobs_uart921600.hpp"
int main(){
 auto h=tr::crypto::sha256(reinterpret_cast<const uint8_t*>("abc"),3);
 const uint8_t es[4]={0xba,0x78,0x16,0xbf}; assert(std::memcmp(h.data(),es,4)==0);
 uint8_t k[32],pt[16],ct[16]; for(int i=0;i<32;++i)k[i]=uint8_t(i); for(int i=0;i<16;++i)pt[i]=uint8_t((i<<4)|i);
 tr::crypto::aes256_block(k,pt,ct);
 const uint8_t ea[4]={0x8e,0xa2,0xb7,0xca}; assert(std::memcmp(ct,ea,4)==0);
 uint8_t iv[16]{1,2,3,4},m[20]="TinyRabbitNano_v3.1",o[20]; std::memcpy(o,m,20);
 tr::crypto::aes256_ctr_xcrypt(k,iv,m,20); assert(std::memcmp(m,o,20)!=0);
 tr::crypto::aes256_ctr_xcrypt(k,iv,m,20); assert(std::memcmp(m,o,20)==0);
 const uint8_t raw[6]={0x11,0,0x22,0,0x33,0x44}; uint8_t enc[16]{},dec[16]{};
 size_t el=tr::hw05::cobs_encode(raw,6,enc); assert(enc[el-1]==0);
 assert(tr::hw05::cobs_decode(enc,el,dec)==6 && std::memcmp(raw,dec,6)==0);
 assert(tr::hw05::kInterBoardBaud==921600 && tr::hw05::crc16_ccitt(reinterpret_cast<const uint8_t*>("123456789"),9)==0x29B1);
 std::puts("P109 RED-TEAM HARDENING: NIST SHA-256 + AES-256-CTR + 921600 COBS/CRC16 PASS!");
 return 0;
}
