#include <cstdio>
#include <cstring>
#include "tr_shuddhi.hpp"
#include "tr_hdc.hpp"

static int pass_cnt = 0, fail_cnt = 0;
static void check(bool c, const char* msg) {
    if (c) ++pass_cnt; else { ++fail_cnt; std::printf("[FAIL] %s\n", msg); }
}

int main() {
    char buf[128];
    bool mod = false;

    // SHUDDHI-PIPE tests
    tr::ShuddhiPipe::enhance("esp32cam kya h", buf, sizeof(buf), &mod);
    check(mod && std::strcmp(buf, "esp32-cam what is") == 0, "01. Hinglish + esp32cam");

    tr::ShuddhiPipe::enhance("code ni chal rha", buf, sizeof(buf), &mod);
    check(mod && std::strcmp(buf, "code not working running") == 0, "02. Hinglish debug");

    tr::ShuddhiPipe::enhance("fix grammer and speling", buf, sizeof(buf), &mod);
    check(mod && std::strcmp(buf, "fix grammar and spelling") == 0, "03. Typo cleanup");

    tr::ShuddhiPipe::enhance("check resiter voltge", buf, sizeof(buf), &mod);
    check(mod && std::strcmp(buf, "check resistor voltage") == 0, "04. Electronics typos");

    tr::ShuddhiPipe::enhance("clean prompt", buf, sizeof(buf), &mod);
    check(!mod && std::strcmp(buf, "clean prompt") == 0, "05. Unchanged clean input");

    // Negative / boundary tests
    check(!tr::ShuddhiPipe::enhance("", buf, sizeof(buf), &mod), "06. Empty input returns false");
    char tiny[8];
    tr::ShuddhiPipe::enhance("very long input string here", tiny, sizeof(tiny), &mod);
    check(std::strlen(tiny) == 7, "07. Truncates safely within small buffer");

    // 2,048-bit HDC tests
    check(sizeof(tr::HDCVector) == 256, "08. HDCVector == 256 bytes");
    auto v_cat = tr::HDCVector::from_token("cat", 3);
    auto v_dog = tr::HDCVector::from_token("dog", 3);
    auto v_red = tr::HDCVector::from_token("red", 3);
    check(v_cat.similarity(v_cat) > 0.999f, "09. Self-similarity == 1.0");
    float orth = v_cat.similarity(v_dog);
    check(orth > 0.42f && orth < 0.58f, "10. Unrelated tokens ~0.50 orthogonal");

    auto bound = tr::HDCVector::bind(v_cat, v_red);
    auto unbound = tr::HDCVector::bind(bound, v_red);
    check(unbound.similarity(v_cat) > 0.999f, "11. XOR bind/unbind exact inverse");

    float psim = v_cat.permute().similarity(v_cat);
    check(psim > 0.42f && psim < 0.58f, "12. Permute orthogonal");

    auto p1 = tr::HDCVector::encode_text("esp32 cam ocr vision");
    auto p2 = tr::HDCVector::encode_text("esp32 cam ocr");
    auto p3 = tr::HDCVector::encode_text("banana mango smoothie");
    check(p1.similarity(p2) > p1.similarity(p3), "13. Phrase similarity ranks related higher");

    auto empty_v = tr::HDCVector::encode_text("");
    check(empty_v.w[0] == 0 && empty_v.w[31] == 0, "14. Empty text yields zero vector");

    std::printf("SLICE 1B RESULTS: %d / %d PASSED\n", pass_cnt, pass_cnt + fail_cnt);
    return fail_cnt == 0 ? 0 : 1;
}
