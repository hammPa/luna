#pragma once

// Implementasi POSIX/Linux. Jangan di-include langsung; pakai platform/app_control.hpp.

#include "platform/process.hpp"

#include <unistd.h>  // getuid

#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>
#include <algorithm>
#include <vector>

namespace app_control {

// Nama proses yang dicoba. Tebakan doctor berasal dari nama peluncur, padahal proses
// aslinya bisa berakhiran .py/.sh/-bin. Nama proses Linux maksimal 15 karakter.
inline std::vector<std::string> process_candidates(const std::string& proc) {
    std::vector<std::string> out;
    for (const char* suffix : {"", ".py", ".sh", "-bin"}) {
        const std::string name = (proc + suffix).substr(0, 15);
        if (std::find(out.begin(), out.end(), name) == out.end()) out.push_back(name);
    }
    return out;
}

inline std::string close_app(const std::string& app_name, const std::string& proc) {
    if (!program_exists("pkill") || !program_exists("pgrep")) {
        throw std::runtime_error("pkill atau pgrep tidak ditemukan di sistem.");
    }

    const std::string uid = std::to_string(getuid());

    // Berhenti di nama pertama yang cocok.
    std::string found;
    for (const auto& name : process_candidates(proc)) {
        const int rc = run_and_wait({"pkill", "-TERM", "-x", "-U", uid, name});
        if (rc == 0) {
            found = name;
            break;
        }
        if (rc != 1) throw std::runtime_error("pkill gagal (kode " + std::to_string(rc) + ").");
    }
    if (found.empty()) {
        return "Proses '" + proc + "' untuk '" + app_name + "' tidak ditemukan (tidak berjalan, "
               "atau nama prosesnya beda). Kalau jendelanya masih terbuka, pakai list_windows "
               "lalu close_window.";
    }

    // Verifikasi: tunggu sampai prosesnya benar-benar hilang (maks ~1,5 detik).
    for (int i = 0; i < 10; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        if (run_and_wait({"pgrep", "-x", "-U", uid, found}) == 1) {
            return "Aplikasi '" + app_name + "' sudah ditutup.";
        }
    }
    return "Permintaan tutup dikirim ke '" + app_name + "', tapi masih berjalan (mungkin menunggu "
           "konfirmasi seperti simpan dokumen). Cek layar, atau pakai list_windows dan "
           "close_window untuk menutup satu jendela.";
}

inline std::string open_url(const std::string& url) {
    if (!program_exists("xdg-open")) {
        throw std::runtime_error("xdg-open tidak ditemukan di sistem.");
    }
    spawn_detached({"xdg-open", url});
    return "Berhasil membuka " + url + " di browser.";
}

}  // namespace app_control