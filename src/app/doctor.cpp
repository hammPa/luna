#include "doctor.hpp"

#include "platform/app_scan.hpp"
#include "platform/terminal.hpp"
#include "utils/config.hpp"
#include "utils/file_utils.hpp"
#include "utils/string_utils.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace doctor {

constexpr std::size_t kMaxShown = 15;

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// "Visual Studio Code" -> "visual-studio-code"
std::string slug(const std::string& name) {
    std::string out;
    for (const unsigned char c : name) {
        if (std::isalnum(c) || c >= 0x80) out += static_cast<char>(std::tolower(c));
        else if (!out.empty() && out.back() != '-') out += '-';
    }
    while (!out.empty() && out.back() == '-') out.pop_back();
    return out;
}

// Tebakan nama proses untuk close_app. Bisa salah (mis. peluncur berupa script).
std::string guess_process(const std::string& run) {
    const std::filesystem::path p = std::filesystem::u8path(run);
#ifdef _WIN32
    std::string name = p.stem().u8string();
#else
    std::string name = p.filename().u8string().substr(0, 15);  // batas pkill -x
#endif
    if (name.find(' ') != std::string::npos || (!name.empty() && name[0] == '-')) name.clear();
    return name;
}

// Sudah ada di "apps"? Dibandingkan nama programnya, bukan nama panggilan.
inline bool is_added(const Config& cfg, const std::string& run) {
    const auto file = [](const std::string& p) {
        return lower(std::filesystem::u8path(p).stem().u8string());
    };
    for (const auto& [name, app] : cfg.apps) {
        if (file(app.run) == file(run)) return true;
    }
    return false;
}

// false = input habis (Ctrl+D / Ctrl+Z).
bool ask(const std::string& question, std::string& answer) {
    std::cout << question << std::flush;
    if (!std::getline(std::cin, answer)) return false;
    answer = trim(answer);
    return true;
}

bool yes(const std::string& question) {
    std::string a;
    return ask(question + " [y/N] ", a) && lower(a) == "y";
}

// Tulis satu entri ke config. Urutan kunci dipertahankan, file lama jadi .bak.
void save(const std::string& config_path, const std::string& name, const std::string& run,
          const std::string& process) {
    namespace fs = std::filesystem;
    const fs::path file = fs::canonical(config_path);  // symlink: ubah file aslinya

    std::ifstream in(file, std::ios::binary);
    nlohmann::ordered_json j = nlohmann::ordered_json::parse(in);
    in.close();

    j["apps"][name] = {{"run", run}, {"process", process}};

    fs::path backup = file;
    backup += ".bak";
    fs::copy_file(file, backup, fs::copy_options::overwrite_existing);

    const fs::perms perms = fs::status(file).permissions();
    write_file_atomic(file, j.dump(2) + "\n");
    fs::permissions(file, perms);
}

// Status environment variable. Nilainya TIDAK PERNAH dicetak.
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

int run_doctor(const std::string& config_path) {
    using namespace doctor;
    if (!stdin_is_tty()) {
        std::cerr << "doctor butuh terminal interaktif.\n";
        return 1;
    }
    try {
        Config cfg = load_config(config_path);  // config rusak = berhenti di sini

        std::cout << "Config: " << std::filesystem::canonical(config_path).string() << "\n";

        print_keys(cfg);

        std::size_t skipped = 0;
        std::vector<app_scan::Found> apps = app_scan::scan(skipped);
        std::sort(apps.begin(), apps.end(), [](const auto& a, const auto& b) {
            return lower(a.name) < lower(b.name);
        });
        std::cout << apps.size() << " aplikasi ditemukan";
        if (skipped) std::cout << " (" << skipped << " dilewati karena butuh argumen)";
        std::cout << ".\n";

        std::cout << "\nBelum ditambahkan:\n";
        std::size_t missing = 0;
        for (const auto& a : apps) {
            if (is_added(cfg, a.run)) continue;
            std::cout << "  " << a.name << "\n";
            ++missing;
        }
        if (missing == 0) std::cout << "  (semua sudah ditambahkan)\n";

        std::string query;
        while (ask("\nCari aplikasi (kosong = selesai): ", query) && !query.empty()) {
            std::vector<app_scan::Found> hits;
            for (const auto& a : apps) {
                if (lower(a.name).find(lower(query)) != std::string::npos) hits.push_back(a);
            }
            if (hits.empty()) {
                std::cout << "Tidak ada yang cocok.\n";
                continue;
            }
            const std::size_t shown = std::min(hits.size(), kMaxShown);
            for (std::size_t i = 0; i < shown; ++i) {
                std::cout << "  " << (i + 1) << ". " << hits[i].name << "  (" << hits[i].run << ")\n";
            }
            if (hits.size() > shown) std::cout << "  ... persempit pencarian.\n";

            std::string pick;
            if (!ask("Nomor (kosong = batal): ", pick)) break;
            if (pick.empty() || pick.size() > 3 ||
                pick.find_first_not_of("0123456789") != std::string::npos) {
                continue;
            }
            const std::size_t n = std::stoul(pick);
            if (n < 1 || n > shown) continue;
            const app_scan::Found& chosen = hits[n - 1];

            // open_app menolak spasi kecuali path absolut.
            if (chosen.run.find(' ') != std::string::npos &&
                !std::filesystem::u8path(chosen.run).is_absolute()) {
                std::cout << "Program ini tidak bisa dipakai (ada spasi).\n";
                continue;
            }

            std::string name, process;
            const std::string name_default = slug(chosen.name);
            if (!ask("Nama untuk Luna [" + name_default + "]: ", name)) break;
            if (name.empty()) name = name_default;
            if (name.empty()) continue;

            const std::string guess = guess_process(chosen.run);
            if (!ask("Nama proses untuk menutupnya [" + guess + "] (- = tidak bisa ditutup): ",
                     process)) {
                break;
            }
            if (process.empty()) process = guess;
            if (process == "-") process.clear();
            if (process.find(' ') != std::string::npos || (!process.empty() && process[0] == '-')) {
                std::cout << "Nama proses tidak boleh berisi spasi atau diawali '-'.\n";
                continue;
            }

            if (cfg.apps.count(name) != 0 && !yes("'" + name + "' sudah ada. Timpa?")) continue;
            std::cout << "\n  " << name << ": run=" << chosen.run << "  process="
                      << (process.empty() ? "(tidak ada)" : process) << "\n";
            if (!yes("Simpan ke config?")) continue;

            save(config_path, name, chosen.run, process);
            cfg.apps[name] = {chosen.run, process};
            std::cout << "Tersimpan. Berlaku setelah Luna dijalankan ulang.\n";
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Gagal: " << e.what() << '\n';
        return 1;
    }
}