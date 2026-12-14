#include <cstdio>
#include <cstring>
#include "../include/tr_webui.hpp"
#include "../include/tr_engine.hpp"

static int pass_cnt = 0;
static int fail_cnt = 0;

static void check(bool cond, const char* label) {
    if (cond) { ++pass_cnt; }
    else { ++fail_cnt; std::printf("[FAIL] %s\n", label); }
}

int main() {
    const char* html = tr::TR_WEBUI_HTML;
    size_t len = std::strlen(html);

    check(len > 500 && len < 18432, "01. Web UI HTML fits under 18 KB flash/RAM budget");
    check(std::strstr(html, "<!DOCTYPE html>") != nullptr &&
          std::strstr(html, "</html>") != nullptr,
          "02. Web UI has valid HTML document boundaries");
    check(std::strstr(html, "http://") == nullptr &&
          std::strstr(html, "https://") == nullptr,
          "03. Adversarial: Zero external CDN/URL dependencies (100% offline)");
    check(std::strstr(html, "/api/ask") != nullptr &&
          std::strstr(html, "/api/time") != nullptr &&
          std::strstr(html, "/api/settings") != nullptr &&
          std::strstr(html, "/mcp") != nullptr,
          "04. All required REST + TINY-MCP + RTC endpoints wired");
    check(std::strstr(html, "memory.rollback") != nullptr,
          "05. KALACHAKRA rollback control exposed in UI");

    const char* root = "build/tr_m3_test";
    tr::TinyRabbitEngine eng;
    check(eng.init(root), "06. Engine mounts vault for RTC sync test");
    eng.vault().set_unix_time(1797228000u);

    tr::TinyRabbitEngine reloaded;
    check(reloaded.init(root) && reloaded.vault().last_unix_time() == 1797228000u,
          "07. Browser RTC unix timestamp persists across reboot in superblock");

    eng.settings().style = tr::VoiceStyle::ENGINEER;
    eng.settings().quant_bits = 4;
    auto r = eng.ask("12 * 12");
    check(std::strcmp(r.reply, "144") == 0,
          "08. ENGINEER voice style returns terse exact SUTRA-VM output");

    std::printf("MILESTONE 3 (WEBUI+RTC) RESULTS: %d / %d PASSED (HTML=%zu bytes)\n",
                pass_cnt, pass_cnt + fail_cnt, len);
    return fail_cnt == 0 ? 0 : 1;
}
