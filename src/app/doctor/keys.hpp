#pragma once

// Status environment variable. Nilainya TIDAK PERNAH dicetak.

#include "utils/config.hpp"

#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

namespace doctor {

inline void print_keys(const Config& cfg) {
    std::map<std::string, std::string> vars;  // nama variabel -> dipakai untuk apa
    const auto need = [&vars](const std::string& var, const std::string& use) {
        if (var.empty()) return;
        std::string& s = vars[var];
        s += (s.empty() ? "" : ", ") + use;
    };
    for (const auto& [name, p] : cfg.providers) {
        need(p.api_key_env, "provider " + name + (name == cfg.active_provider ? " (aktif)" : ""));
    }
    if (!cfg.search_provider.empty()) need(cfg.search_api_key_env, "pencarian " + cfg.search_provider);
    need(cfg.telegram_token_env, "bot Telegram");
    need("LUNA_TOTP_SECRET", "kode authenticator Telegram");

    std::cout << "\nAPI key dan secret:\n";
    for (const auto& [var, use] : vars) {
        const char* v = std::getenv(var.c_str());
        const bool set = v != nullptr && *v != '\0';
        std::cout << (set ? "  [ada]    " : "  [BELUM]  ") << var << "  - " << use << "\n";
    }
    std::cout << "\n";
}

}  // namespace doctor