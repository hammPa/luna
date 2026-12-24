#pragma once

// Implementasi Windows. Jangan di-include langsung; pakai platform/app_control.hpp.
// Belum berfungsi: run_and_wait di process_win.hpp masih stub (W8), jadi
// close_app melempar "belum didukung" sampai CreateProcessW ditulis.

#include "platform/process.hpp"

#include <stdexcept>
#include <string>

namespace app_control {

inline std::string close_app(const std::string& app_name, const std::string& proc) {
    // Nama proses Windows memakai ekstensi (notepad.exe); tambahkan bila belum ada.
    std::string image = proc;
    if (image.size() < 4 || image.compare(image.size() - 4, 4, ".exe") != 0) image += ".exe";

    // Tanpa /F: taskkill meminta tutup dengan sopan (setara SIGTERM).
    const int rc = run_and_wait({"taskkill", "/IM", image});
    if (rc == 128) return "Aplikasi '" + app_name + "' sedang tidak berjalan.";
    if (rc != 0) {
        throw std::runtime_error("taskkill gagal (kode " + std::to_string(rc) + ").");
    }
    return "Permintaan tutup dikirim ke '" + app_name + "'.";
}

}  // namespace app_control