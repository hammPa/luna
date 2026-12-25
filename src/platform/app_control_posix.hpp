#pragma once

// Implementasi POSIX/Linux. Jangan di-include langsung; pakai platform/app_control.hpp.

#include "platform/process.hpp"

#include <unistd.h>  // getuid

#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

namespace app_control {

inline std::string close_app(const std::string& app_name, const std::string& proc) {
    if (!program_exists("pkill") || !program_exists("pgrep")) {
        throw std::runtime_error("pkill atau pgrep tidak ditemukan di sistem.");
    }

    const std::string uid = std::to_string(getuid());

    const int rc = run_and_wait({"pkill", "-TERM", "-x", "-U", uid, proc});
    if (rc == 1) return "Aplikasi '" + app_name + "' sedang tidak berjalan.";
    if (rc != 0) {
        throw std::runtime_error("pkill gagal (kode " + std::to_string(rc) + ").");
    }

    // Verifikasi: tunggu sampai prosesnya benar-benar hilang (maks ~1,5 detik).
    for (int i = 0; i < 10; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        if (run_and_wait({"pgrep", "-x", "-U", uid, proc}) == 1) {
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