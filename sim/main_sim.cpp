#include <cstdio>
#include <cstring>
#include <string>
#include <iostream>
#include "../include/tr_engine.hpp"

int main(int argc, char** argv) {
    const char* vault_root = (argc > 1) ? argv[1] : "build/sim_sd";
    tr::TinyRabbitEngine engine;
    engine.init(vault_root);

    std::printf("========================================================\n");
    std::printf("  %s (%s) — Termux/PC C++17 Simulator\n", tr::SYSTEM_NAME, tr::SYSTEM_VERSION);
    std::printf("  Owner Lock : %s\n", tr::OWNER_NAME);
    std::printf("  Vault Root : %s (Epoch %u, %u records)\n",
                vault_root, engine.vault().active_epoch(), engine.vault().record_count());
    std::printf("========================================================\n");
    std::printf("Commands: 'learn k = v', 'remember k = v', '/pin <p>', '/epoch', '/rollback', '/mcp', 'exit'\n\n");

    std::string line;
    while (true) {
        std::printf("AKM > ");
        if (!std::getline(std::cin, line)) break;
        if (line == "exit" || line == "quit") break;
        if (line.rfind("/pin ", 0) == 0 && line.size() > 5) {
            engine.vault().set_mag_pin(line.c_str() + 5);
            std::printf("Rabbit > MAG PIN updated.\n");
            continue;
        }
        if (line == "/epoch") {
            std::printf("Rabbit > New epoch started: %u\n", engine.vault().begin_epoch());
            continue;
        }
        if (line == "/rollback") {
            bool ok = engine.vault().rollback_epoch();
            std::printf("Rabbit > Rollback %s -> Active Epoch: %u\n",
                        ok ? "OK" : "FAILED (at epoch 1)", engine.vault().active_epoch());
            continue;
        }
        if (line == "/mcp") {
            char jbuf[1024];
            engine.handle_mcp_json("{\"jsonrpc\":\"2.0\",\"method\":\"sys.status\",\"id\":1}", jbuf, sizeof(jbuf));
            std::printf("TINY-MCP > %s\n", jbuf);
            continue;
        }

        auto resp = engine.ask(line.c_str());
        if (resp.prompt_enhanced) {
            std::printf("  [SHUDDHI-PIPE] Understood as: %s\n", resp.cleaned_prompt);
        }
        std::printf("Rabbit [Gear %u | conf %.0f%%] > %s\n\n",
                    static_cast<unsigned>(resp.gear_used), resp.confidence * 100.0f, resp.reply);
    }
    return 0;
}
