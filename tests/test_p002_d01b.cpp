#include <cstdio>
#include "../domains/01_core_architecture/parts/d01_core_b.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void chk(bool c, const char* s) { if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", s); } }
static void inc_task(uint32_t, void* ctx) { (*static_cast<int*>(ctx))++; }

int main() {
    using namespace tr::d01;

    chk(PratyaharaTable::to_mask({1, 3}) == 0b1110ULL && PratyaharaTable::contains({1, 3}, 2) && !PratyaharaTable::contains({1, 3}, 4), "01. Pratyahara 2-byte range bitset works");
    chk(PratyaharaTable::to_mask({5, 2}) == 0ULL, "02. Adversarial: inverted Pratyahara range yields 0");

    PaniniRuleEngine<8> eng;
    RuleScope parent{0b0001u};
    eng.add_rule(1, parent, 0b0000u, 100, 1); // general rule
    eng.add_rule(2, parent, 0b0010u, 200, 5); // specific Apavada override
    auto r_gen = eng.resolve(0b0001u);
    auto r_ovr = eng.resolve(0b0011u);
    chk(r_gen.ok() && r_gen.val == 100 && r_ovr.ok() && r_ovr.val == 200, "03. Anuvrtti inheritance + Apavada override works");

    PaniniFsm<4> fsm;
    fsm.add_edge(0, {1, 2}, 1);
    fsm.add_edge(1, {3, 4}, 2);
    float logits[6] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
    fsm.mask_logits(logits, 6);
    chk(logits[0] < -1e20f && logits[1] == 2.0f && logits[3] < -1e20f, "04. Panini-Backus FSM masks invalid logits");
    chk(fsm.step(2) && !fsm.step(1) && fsm.step(4) && fsm.state == 2, "05. FSM rejects illegal syntax & advances on valid symbol");

    EventBus<2> bus;
    EventPacket e1{EventKind::QUERY, CorePin::B_PANINI_MATH, CorePin::A_SHILPA_PSRAM, 10, 42}, out{};
    chk(bus.publish(e1) && bus.publish(e1) && !bus.publish(e1) && bus.dropped == 1 && bus.consume(out) && out.payload == 42, "06. EventBus tracks overflow drops cleanly");

    CoopScheduler<4> sched;
    int ticks = 0;
    sched.add(1, CorePin::C_YANTRA_WDT, 100, inc_task, &ticks);
    sched.tick(50); sched.tick(100); sched.tick(150); sched.tick(200);
    chk(ticks == 2, "07. Cooperative scheduler fires strictly on period");

    chk(elapsed_ms(5u, 0xFFFFFFFBu) == 10u, "08. Wrap-safe monotonic clock delta handles 32-bit rollover");

    uint8_t msg[4] = {10, 20, 30, 40};
    auto gh = GhanapathaCheck::compute(msg, 4);
    uint8_t swapped[4] = {40, 30, 20, 10};
    chk(gh.verify(msg, 4) && !gh.verify(swapped, 4), "09. Ghanapatha dual-pass catches byte reordering");

    chk(katapayadi_hash("Panini") == katapayadi_hash("PANINI") && katapayadi_hash("Panini") > 0, "10. Katapayadi mnemonic hash is case-invariant & deterministic");
    chk(backoff_delay_ms(0) == 50 && backoff_delay_ms(3) == 400 && backoff_delay_ms(9) == 2000, "11. Exponential backoff caps safely");

    FaultLatch latch;
    latch.init(0xA4B3ULL);
    latch.trip(99);
    chk(latch.tripped && !latch.clear_with_key(123) && latch.clear_with_key(0xA4B3ULL) && !latch.tripped && core_b_self_test(), "12. Sticky FaultLatch blocks wrong unlock key & self-test passes");

    std::printf("PHASE 002 (D01-B PARTS 21-40) RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
