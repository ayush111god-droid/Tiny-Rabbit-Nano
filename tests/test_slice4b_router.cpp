#include <cstdio>
#include <cstring>
#include "../include/tr_bus_cobs.hpp"
#include "../include/tr_engine.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool cond, const char* label) {
    if (cond) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", label); }
}

int main() {
    tr::TinyRabbitEngine cam_engine;
    check(cam_engine.init("build/tr_m4b_test"), "01. CAM_A engine mounts vault");

    tr::VC02Parser vc;
    tr::VoiceCmdId vcmd = tr::VoiceCmdId::NONE;
    const uint8_t vc_bytes[] = {0xAA, 0x55, 0x01, static_cast<uint8_t>(0x01 ^ 0x5A)};
    bool decoded = false;
    for (uint8_t b : vc_bytes) if (vc.feed(b, vcmd)) decoded = true;
    check(decoded && vcmd == tr::VoiceCmdId::WAKE, "02. IO_C decodes VC-02 WAKE frame");

    const char* q = tr::VC02Parser::cmd_to_query(vcmd);
    tr::BusPacket req{};
    req.src = static_cast<uint8_t>(tr::NodeId::IO_C);
    req.dst = static_cast<uint8_t>(tr::NodeId::CAM_A);
    req.type = static_cast<uint8_t>(tr::BusMsgType::VOICE_CMD);
    req.seq = 1;
    req.payload_len = static_cast<uint8_t>(std::strlen(q));
    std::memcpy(req.payload, q, req.payload_len);

    uint8_t wire[tr::BUS_MAX_WIRE] = {};
    size_t wlen = tr::bus_pack(req, wire, sizeof(wire));
    check(wlen > 0, "03. IO_C packs VOICE_CMD over COBS+CRC16");

    tr::BusPacket cam_rx{};
    check(tr::bus_unpack(wire, wlen, cam_rx), "04. CAM_A unpacks routed frame intact");

    char qbuf[tr::BUS_MAX_PAYLOAD + 1] = {};
    std::memcpy(qbuf, cam_rx.payload, cam_rx.payload_len);
    auto ans = cam_engine.ask(qbuf);

    tr::BusPacket rep{};
    rep.src = static_cast<uint8_t>(tr::NodeId::CAM_A);
    rep.dst = static_cast<uint8_t>(tr::NodeId::IO_C);
    rep.type = static_cast<uint8_t>(tr::BusMsgType::REPLY);
    rep.seq = cam_rx.seq;
    size_t rlen = std::strlen(ans.reply);
    if (rlen > tr::BUS_MAX_PAYLOAD) rlen = tr::BUS_MAX_PAYLOAD;
    rep.payload_len = static_cast<uint8_t>(rlen);
    std::memcpy(rep.payload, ans.reply, rlen);

    size_t rep_wlen = tr::bus_pack(rep, wire, sizeof(wire));
    tr::BusPacket io_rx{};
    check(rep_wlen > 0 && tr::bus_unpack(wire, rep_wlen, io_rx), "05. REPLY round-trips CAM_A -> IO_C");

    char rbuf[tr::BUS_MAX_PAYLOAD + 1] = {};
    std::memcpy(rbuf, io_rx.payload, io_rx.payload_len);
    check(std::strstr(rbuf, tr::OWNER_NAME) != nullptr,
          "06. IO_C receives verified Owner Lock reply over cluster bus");

    std::printf("MILESTONE 4B (CLUSTER ROUTER) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
