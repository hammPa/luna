#pragma once

// Stub Windows. Jangan di-include langsung; pakai platform/process.hpp.
// Semua fungsi gagal tertutup sampai CreateProcessW + quoting argv ditulis (W8).

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

inline void spawn_detached(const std::vector<std::string>&) {
    throw std::runtime_error("Menjalankan proses belum didukung di Windows.");
}

inline bool program_exists(const std::string&) { return false; }

inline int run_and_wait(const std::vector<std::string>&) {
    throw std::runtime_error("Menjalankan proses belum didukung di Windows.");
}

struct CaptureResult {
    int exit_code = -1;
    std::string out;
};

inline CaptureResult run_capture(const std::vector<std::string>&,
                                 const std::string& = "",
                                 std::size_t = 64 * 1024) {
    throw std::runtime_error("Menjalankan proses belum didukung di Windows.");
}