#pragma once

// Lihat, isi, ubah, dan hapus API key / secret. Nilainya TIDAK PERNAH dicetak.

#include "app/doctor/add_app.hpp"  // yes()
#include "app/doctor/menu.hpp"
#include "platform/env_store.hpp"
#include "utils/config.hpp"

#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace doctor {

// Nama variabel -> dipakai untuk apa, diambil dari config.
inline std::map<std::string, std::string> secret_vars(const Config& cfg) {
    std::map<std::string, std::string> vars;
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
    return vars;
}

// Buang spasi, baris baru, dan sepasang tanda kutip yang ikut tertempel.
inline std::string clean_secret(std::string s) {
    const auto trim_ws = [](std::string& v) {
        const auto a = v.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) { v.clear(); return; }
        v = v.substr(a, v.find_last_not_of(" \t\r\n") - a + 1);
    };
    trim_ws(s);
    if (s.size() >= 2 && (s.front() == '"' || s.front() == '\'') && s.back() == s.front()) {
        s = s.substr(1, s.size() - 2);
        trim_ws(s);
    }
    return s;
}

// Input tersembunyi. Kosong = dibatalkan.
inline std::string ask_secret(const std::string& title) {
    using namespace ftxui;
    auto screen = ScreenInteractive::TerminalOutput();
    screen.TrackMouse(false);
    std::string value;
    bool accepted = false;

    InputOption option;
    option.password = true;
    option.multiline = false;
    option.on_enter = [&] {
        accepted = true;
        screen.ExitLoopClosure()();
    };
    auto input = Input(&value, "tempel atau ketik", option);
    auto view = Renderer(input, [&] {
        return vbox({
            text(title) | bold | color(theme::accent),
            input->Render() | border,
            text("Enter simpan · Esc batal") | color(theme::muted),
        });
    });
    auto app = CatchEvent(view, [&](const Event& e) {
        if (e != Event::Escape) return false;
        screen.ExitLoopClosure()();
        return true;
    });
    screen.Loop(app);
    return accepted ? clean_secret(value) : "";
}

inline std::string secret_state(const std::string& var) {
    const char* v = std::getenv(var.c_str());
    const bool active = v != nullptr && *v != '\0';
    bool saved = false;
    try {
        saved = env_store::stored(var);
    } catch (const std::exception&) {  // shell tidak didukung: tetap bisa dilihat
    }
    if (active) return saved ? "terisi (tersimpan)" : "terisi (environment)";
    return saved ? "tersimpan, belum aktif di terminal ini" : "kosong";
}

inline void edit_secret(const std::string& var) {
    const int action = choose(var, {"Isi / ubah", "Hapus", "Kembali"});
    if (action != 0 && action != 1) return;
    try {
        const std::size_t line = env_store::outside_line(var);
        const std::string where = line ? "baris " + std::to_string(line) + " di " : "";

        if (action == 0) {
            const std::string value = ask_secret("Nilai baru untuk " + var);
            if (value.empty()) {
                std::cout << "Dibatalkan.\n\n";
                return;
            }
            if (line && !yes(var + " sudah ada di " + where + env_store::target_label() +
                             ". Ubah baris itu?")) {
                std::cout << "Dibiarkan.\n\n";
                return;
            }
            env_store::save(var, value);
            std::cout << "Tersimpan di " << env_store::target_label() << ".\n";
        } else {
            if (!env_store::stored(var)) {
                std::cout << var << " tidak ada di " << env_store::target_label() << ".\n\n";
                return;
            }
            if (!yes("Hapus " + var + " dari " + where + env_store::target_label() + "?")) return;
            env_store::erase(var);
            std::cout << "Dihapus.\n";
        }
        const std::string warn = env_store::warning();
        if (!warn.empty()) std::cout << warn << "\n";
        std::cout << env_store::reload_hint() << "\n\n";
    } catch (const std::exception& e) {
        std::cout << "Gagal: " << e.what() << "\n\n";
    }
}

inline void secrets_flow(const Config& cfg) {
    const auto vars = secret_vars(cfg);
    while (std::cin) {
        std::vector<std::string> names, items;
        for (const auto& [var, use] : vars) {
            names.push_back(var);
            items.push_back(var + "  [" + secret_state(var) + "]  - " + use);
        }
        items.push_back("Kembali");
        const int pick = choose("API key dan secret", items);
        if (pick < 0 || pick >= static_cast<int>(names.size())) return;
        edit_secret(names[static_cast<std::size_t>(pick)]);
    }
}

}  // namespace doctor