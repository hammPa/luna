#pragma once

// Cari aplikasi terpasang, pilih, lalu tulis ke "apps" di config.

#include "app/doctor/menu.hpp"
#include "platform/app_scan.hpp"
#include "utils/config.hpp"
#include "utils/file_utils.hpp"
#include "utils/string_utils.hpp"

#include <nlohmann/json.hpp>

#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace doctor {

inline std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// "Visual Studio Code" -> "visual-studio-code"
inline std::string slug(const std::string& name) {
    std::string out;
    for (const unsigned char c : name) {
        if (std::isalnum(c) || c >= 0x80) out += static_cast<char>(std::tolower(c));
        else if (!out.empty() && out.back() != '-') out += '-';
    }
    while (!out.empty() && out.back() == '-') out.pop_back();
    return out;
}

// Tebakan nama proses untuk close_app. Bisa salah (mis. peluncur berupa script).
inline std::string guess_process(const std::string& run) {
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
inline bool ask(const std::string& question, std::string& answer) {
    std::cout << question << std::flush;
    if (!std::getline(std::cin, answer)) return false;
    answer = trim(answer);
    return true;
}

inline bool yes(const std::string& question) {
    std::string a;
    return ask(question + " [y/N] ", a) && lower(a) == "y";
}

// Tulis satu entri ke config. Urutan kunci dipertahankan, file lama jadi .bak.
inline void save(const std::string& config_path, const std::string& name,
                 const std::string& run, const std::string& process) {
    namespace fs = std::filesystem;
    const fs::path file = fs::canonical(config_path);  // symlink: ubah file aslinya

    std::ifstream in(file, std::ios::binary);
    nlohmann::ordered_json j = nlohmann::ordered_json::parse(in);
    in.close();

    j["apps"][name] = {{"run", run}, {"process", process}};

    fs::path backup = file;
    backup += ".bak";
    // MinGW mengabaikan overwrite_existing di Windows: hapus cadangan lama dulu.
    fs::remove(backup);
    fs::copy_file(file, backup);

    const fs::perms perms = fs::status(file).permissions();
    write_file_atomic(file, j.dump(2) + "\n");
    fs::permissions(file, perms);
}

// Tanya nama dan proses, konfirmasi, lalu simpan.
inline void add_one(const std::string& config_path, Config& cfg, const app_scan::Found& chosen) {
    // open_app menolak spasi kecuali path absolut.
    if (chosen.run.find(' ') != std::string::npos &&
        !std::filesystem::u8path(chosen.run).is_absolute()) {
        std::cout << "Program ini tidak bisa dipakai (ada spasi).\n";
        return;
    }

    std::string name, process;
    const std::string name_default = slug(chosen.name);
    if (!ask("Nama untuk Luna [" + name_default + "]: ", name)) return;
    if (name.empty()) name = name_default;
    if (name.empty()) return;

    const std::string guess = guess_process(chosen.run);
    if (!ask("Nama proses untuk menutupnya [" + guess + "] (- = tidak bisa ditutup): ",
             process)) {
        return;
    }
    if (process.empty()) process = guess;
    if (process == "-") process.clear();
    if (process.find(' ') != std::string::npos || (!process.empty() && process[0] == '-')) {
        std::cout << "Nama proses tidak boleh berisi spasi atau diawali '-'.\n";
        return;
    }

    if (cfg.apps.count(name) != 0 && !yes("'" + name + "' sudah ada. Timpa?")) return;
    std::cout << "\n  " << name << ": run=" << chosen.run << "  process="
              << (process.empty() ? "(tidak ada)" : process) << "\n";
    if (!yes("Simpan ke config?")) return;

    save(config_path, name, chosen.run, process);
    cfg.apps[name] = {chosen.run, process};
    std::cout << "Tersimpan. Berlaku setelah Luna dijalankan ulang.\n";
}

// Ulangi pencarian sampai kata kunci dikosongkan.
inline void add_app_flow(const std::string& config_path, Config& cfg,
                         const std::vector<app_scan::Found>& apps) {
    std::string query;
    while (ask("\nCari aplikasi (kosong = kembali): ", query) && !query.empty()) {
        std::vector<app_scan::Found> hits;
        std::vector<std::string> labels;
        for (const auto& a : apps) {
            if (lower(a.name).find(lower(query)) == std::string::npos) continue;
            hits.push_back(a);
            labels.push_back(a.name + "  (" + a.run + ")");
        }
        if (hits.empty()) {
            std::cout << "Tidak ada yang cocok.\n";
            continue;
        }
        const int pick = choose("Pilih aplikasi:", labels);
        std::cout << "\n";
        if (pick >= 0) add_one(config_path, cfg, hits[static_cast<std::size_t>(pick)]);
    }
}

// Daftar yang belum ditambahkan, bisa digulir. Enter = tambahkan, Esc = kembali.
inline void missing_flow(const std::string& config_path, Config& cfg,
                         const std::vector<app_scan::Found>& apps) {
    while (std::cin) {
        std::vector<app_scan::Found> missing;
        std::vector<std::string> labels;
        for (const auto& a : apps) {
            if (is_added(cfg, a.run)) continue;
            missing.push_back(a);
            labels.push_back(a.name);
        }
        if (missing.empty()) {
            std::cout << "Semua aplikasi sudah ditambahkan.\n\n";
            return;
        }
        const int pick = choose("Belum ditambahkan:", labels);
        std::cout << "\n";
        if (pick < 0) return;
        add_one(config_path, cfg, missing[static_cast<std::size_t>(pick)]);
        std::cout << "\n";
    }
}

}  // namespace doctor