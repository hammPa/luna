#pragma once

// Implementasi Linux. Jangan di-include langsung; pakai platform/env_store.hpp.

#include "utils/shell_rc.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace env_store {

// File rc sesuai shell; symlink diikuti supaya symlink-nya tetap ada.
inline std::filesystem::path rc_path() {
    namespace fs = std::filesystem;
    const char* home = std::getenv("HOME");
    const char* shell = std::getenv("SHELL");
    if (!home || !*home) throw std::runtime_error("HOME kosong.");
    const std::string name = shell ? fs::path(shell).filename().string() : "";
    fs::path file;
    if (name == "zsh") {
        const char* z = std::getenv("ZDOTDIR");
        file = fs::path(z && *z ? z : home) / ".zshrc";
    } else if (name == "bash") {
        file = fs::path(home) / ".bashrc";
    } else {
        throw std::runtime_error("Shell '" + name + "' belum didukung (hanya zsh dan bash).");
    }
    return fs::exists(file) ? fs::canonical(file) : file;
}

inline std::string read_rc(const std::filesystem::path& file) {
    if (!std::filesystem::exists(file)) return "";
    std::ifstream in(file, std::ios::binary);
    if (!in) throw std::runtime_error("Tidak bisa membaca " + file.string());
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

// Cadangkan, tulis ke file sementara, lalu ganti. Izin file dipertahankan.
inline void write_rc(const std::filesystem::path& file, const std::string& text) {
    namespace fs = std::filesystem;
    const auto owner = fs::perms::owner_read | fs::perms::owner_write;
    const bool existed = fs::exists(file);
    const fs::perms mode = existed ? fs::status(file).permissions() : owner;
    if (existed) {
        const fs::path backup = file.string() + ".luna.bak";
        fs::remove(backup);
        fs::copy_file(file, backup);
        fs::permissions(backup, owner);  // isinya bisa memuat secret
    }
    const fs::path tmp = file.string() + ".luna.tmp";
    fs::remove(tmp);
    { std::ofstream create(tmp); }
    fs::permissions(tmp, owner);
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << text;
        if (!out.flush()) throw std::runtime_error("Gagal menulis " + tmp.string());
    }
    fs::permissions(tmp, mode);
    fs::rename(tmp, file);
}

inline std::string target_label() { return rc_path().string(); }

inline bool stored(const std::string& name) {
    return !shell_rc::find(shell_rc::split(read_rc(rc_path())), name).empty();
}

// Nomor baris kalau key sudah ada di luar blok luna, 0 kalau tidak.
inline std::size_t outside_line(const std::string& name) {
    const auto lines = shell_rc::split(read_rc(rc_path()));
    const auto found = shell_rc::find(lines, name);
    if (found.empty() || shell_rc::in_block(lines, found.back().index)) return 0;
    return found.back().index + 1;
}

inline void save(const std::string& name, const std::string& value) {
    const auto file = rc_path();
    write_rc(file, shell_rc::set(read_rc(file), name, value));
    setenv(name.c_str(), value.c_str(), 1);
}

inline void erase(const std::string& name) {
    const auto file = rc_path();
    write_rc(file, shell_rc::remove(read_rc(file), name));
    unsetenv(name.c_str());
}

inline std::string warning() {
    namespace fs = std::filesystem;
    for (fs::path dir = rc_path().parent_path(); !dir.empty(); dir = dir.parent_path()) {
        if (fs::exists(dir / ".git")) {
            return "Peringatan: " + rc_path().string() + " berada di dalam repo git (" +
                   dir.string() + "). Jangan sampai secret ikut di-commit.";
        }
        if (dir == dir.root_path()) break;
    }
    return "";
}

inline std::string reload_hint() {
    return "Terminal yang sudah terbuka belum berubah: jalankan 'source " + rc_path().string() +
           "' atau buka terminal baru.";
}

}  // namespace env_store