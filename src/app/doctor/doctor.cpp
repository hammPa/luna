#include "app/doctor/doctor.hpp"

#include "app/doctor/add_app.hpp"
#include "app/doctor/keys.hpp"
#include "app/doctor/menu.hpp"
#include "platform/app_scan.hpp"
#include "platform/terminal.hpp"
#include "utils/config.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

int run_doctor(const std::string& config_path) {
    using namespace doctor;
    if (!stdin_is_tty() || !stdout_is_tty()) {
        std::cerr << "doctor butuh terminal interaktif.\n";
        return 1;
    }
    try {
        Config cfg = load_config(config_path);  // config rusak = berhenti di sini

        std::cout << "Config: " << std::filesystem::canonical(config_path).string() << "\n";

        std::size_t skipped = 0;
        std::vector<app_scan::Found> apps = app_scan::scan(skipped);
        std::sort(apps.begin(), apps.end(), [](const auto& a, const auto& b) {
            return lower(a.name) < lower(b.name);
        });
        std::cout << apps.size() << " aplikasi ditemukan";
        if (skipped) std::cout << " (" << skipped << " dilewati karena butuh argumen)";
        std::cout << ".\n\n";

        const std::vector<std::string> items = {
            "API key dan secret (lihat / isi / hapus)",
            "Tambah aplikasi",
            "Lihat aplikasi yang belum ditambahkan",
            "Keluar",
        };
        while (std::cin) {
            const int pick = choose("Luna doctor", items);
            std::cout << "\n";
            if (pick == 0) secrets_flow(cfg);
            else if (pick == 1) add_app_flow(config_path, cfg, apps);
            else if (pick == 2) missing_flow(config_path, cfg, apps);
            else break;  // Keluar, Esc, atau Ctrl+C
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Gagal: " << e.what() << '\n';
        return 1;
    }
}