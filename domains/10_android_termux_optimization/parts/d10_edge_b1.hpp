#pragma once
#include <cstdint>
namespace tr::d10 {
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// D10P21-P22: AI-Thinker VC-02 offline voice command decoder & debounce
enum class Vc02Cmd : u8 { NONE=0, WAKE=1, STOP=2, CAPTURE=3, STATUS=4, SLEEP=5 };
inline Vc02Cmd decode_vc02_code(u8 raw) {
  switch (raw) {
    case 0x01: return Vc02Cmd::WAKE;
    case 0x02: return Vc02Cmd::STOP;
    case 0x03: return Vc02Cmd::CAPTURE;
    case 0x04: return Vc02Cmd::STATUS;
    case 0x05: return Vc02Cmd::SLEEP;
    default:   return Vc02Cmd::NONE;
  }
}
struct Vc02Debounce {
  u8 last_code=0; u32 last_ms=0, win_ms=400;
  bool accept(u8 code, u32 now_ms) {
    if (code==last_code && (now_ms-last_ms)<win_ms) return false;
    last_code=code; last_ms=now_ms; return true;
  }
};
// D10P23: OV2640 camera resolution & RGB565 frame byte helper
enum class Ov2640Mode : u8 { QQVGA=0, QVGA=1, VGA=2, SVGA=3 };
inline void ov2640_dims(Ov2640Mode m, u32& w, u32& h) {
  static constexpr u16 W[4]={160,320,640,800}, H[4]={120,240,480,600};
  u8 i=u8(m)&3u; w=W[i]; h=H[i];
}
inline u32 ov2640_rgb565_bytes(Ov2640Mode m) { u32 w=0,h=0; ov2640_dims(m,w,h); return w*h*2u; }
// D10P24-P25: 1-bit SD_MMC config validator & 32KB chunk reader
struct SdMmc1BitCfg {
  u8 bus_width=1; u32 freq_khz=20000; bool gpio4_free=true;
  bool valid() const { return bus_width==1u && freq_khz<=20000u && gpio4_free; }
};
struct SdChunkReader {
  u32 total=0, off=0, chunk=32768u;
  u32 next_len() const { u32 r=total>off?total-off:0u; return r>chunk?chunk:r; }
  void advance(u32 n) { off = (off+n>total) ? total : off+n; }
  bool eof() const { return off>=total; }
};
// D10P26-P27: Cross-board 12-byte RPC header & hop router (A<->B<->C/Host)
struct RpcHeader { u16 magic=0x5254u; u8 src=0, dst=0, op=0, pad=0; u16 seq=0; u32 len=0; };
inline u8 rpc_next_hop(u8 src, u8 dst) {
  if (src==dst) return dst;
  if (src==0u && dst==2u) return 1u;
  if (src==2u && dst==0u) return 1u;
  return dst;
}
// D10P28-P30: 64B UART ring buffer, LE readers & heartbeat monitor
struct RingByteBuf64 {
  u8 buf[64]{}; u8 hd=0, tl=0, cnt=0;
  bool push(u8 v) { if (cnt>=64u) return false; buf[tl++&63u]=v; ++cnt; return true; }
  bool pop(u8& v) { if (!cnt) return false; v=buf[hd++&63u]; --cnt; return true; }
};
inline u16 le16_read(const u8* p) { return u16(u16(p[0]) | (u16(p[1])<<8u)); }
inline u32 le32_read(const u8* p) { return u32(p[0])|(u32(p[1])<<8u)|(u32(p[2])<<16u)|(u32(p[3])<<24u); }
struct HeartbeatMonitor {
  u32 last_ms=0, timeout_ms=3000;
  void beat(u32 now_ms) { last_ms=now_ms; }
  bool alive(u32 now_ms) const { return (now_ms - last_ms) <= timeout_ms; }
};
} // namespace tr::d10
