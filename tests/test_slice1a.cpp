#include <cstdio>
#include <cmath>
#include <cstring>
#include "tr_config.hpp"
#include "tr_vedic_math.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool c, const char* msg) {
    if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", msg); }
}

int main() {
    // Struct & integrity tests
    check(sizeof(tr::ChakraHeader) == 32, "01. ChakraHeader == 32B");
    check(sizeof(tr::MeruSuperblock) == 32, "02. MeruSuperblock == 32B");
    check(tr::crc32c("AKM", 3) != tr::crc32c("AKN", 3), "03. CRC-32C 1-bit flip");
    check(tr::fnv1a_32("esp32", 5) != tr::fnv1a_32("esp33", 5), "04. FNV-1a distinct");
    check(std::strstr(tr::OWNER_NAME, "AKM") != nullptr, "05. Owner Lock present");

    // Positive math & circuit tests
    auto eq = [](const char* q, double exp, const char* name) {
        auto r = tr::VedicMathEngine::evaluate(q);
        check(r.ok && std::fabs(r.value - exp) < 1e-4, name);
    };
    eq("125 * 8 + 40", 1040.0, "06. Basic precedence");
    eq("(15 + 25) * 3 / 4", 30.0, "07. Parentheses");
    eq("2^10", 1024.0, "08. Exponent 2^10");
    eq("sqrt(144) + 8", 20.0, "09. Sqrt");
    eq("5 / 0.02", 250.0, "10. Ohm's law R=V/I");
    eq("5 * 2.5", 12.5, "11. Power P=V*I");

    // Negative / boundary tests (UEIP required)
    check(!tr::VedicMathEngine::evaluate("10 / 0").ok, "12. Reject div-by-zero");
    check(!tr::VedicMathEngine::evaluate("sqrt(-9)").ok, "13. Reject sqrt(-9)");
    check(!tr::VedicMathEngine::evaluate("log(0)").ok, "14. Reject log(0)");
    check(!tr::VedicMathEngine::evaluate("(5 + 3").ok, "15. Reject unclosed paren");

    std::printf("SLICE 1A RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
