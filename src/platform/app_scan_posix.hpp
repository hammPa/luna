#pragma once

// Implementasi Linux: membaca file .desktop. Jangan di-include langsung;
// pakai platform/app_scan.hpp.

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace app_scan {

namespace detail {

// Baris Exec -> nama program. false = butuh argumen, jadi tidak bisa dipakai 'run'.
// Kode isian (%u, %F, --uri=%U) diabaikan. Tanda kutip hanya dibuang di program.
inline bool program_from_exec(const std::string& exec, std::string& program) {
    std::istringstream ss(exec);
    std::string tok;
    program.clear();
    while (ss >> tok) {
        if (program.empty()) {
            if (tok.size() >= 2 && tok.front() == '"' && tok.back() == '"') {
                tok = tok.substr(1, tok.size() - 2);
            }
            if (tok.empty() || tok.find('"') != std::string::npos) return false;
            program = tok;
        } else if (tok.find('%') == std::string::npos) {
            return false;
        }
    }
    return !program.empty();
}

inline void read_desktop(const std::filesystem::path& file, std::vector<Found>& out,
                         std::size_t& skipped) {
    std::ifstream in(file);
    std::string line, name, exec, type;
    bool in_entry = false, hidden = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && line.front() == '[') {
            in_entry = (line == "[Desktop Entry]");
            continue;
        }
        if (!in_entry) continue;
        const auto value = [&line](const char* key) {
            return line.substr(std::string(key).size());
        };
        if (line.rfind("Name=", 0) == 0) name = value("Name=");
        else if (line.rfind("Exec=", 0) == 0) exec = value("Exec=");
        else if (line.rfind("Type=", 0) == 0) type = value("Type=");
        else if (line == "NoDisplay=true" || line == "Hidden=true" || line == "Terminal=true") {
            hidden = true;
        }
    }
    if (hidden || type != "Application" || name.empty() || exec.empty()) return;

    std::string program;
    if (!program_from_exec(exec, program)) {
        ++skipped;
        return;
    }
    out.push_back({name, program});
}

}  // namespace detail

inline std::vector<Found> scan(std::size_t& skipped) {
    namespace fs = std::filesystem;
    skipped = 0;

    // Urutan penting: milik pengguna menimpa milik sistem (nama file sama).
    std::vector<fs::path> dirs;
    const char* home = std::getenv("HOME");
    if (home) {
        dirs.push_back(fs::path(home) / ".local/share/applications");
        dirs.push_back(fs::path(home) / ".local/share/flatpak/exports/share/applications");
    }
    dirs.push_back("/usr/local/share/applications");
    dirs.push_back("/usr/share/applications");
    dirs.push_back("/var/lib/flatpak/exports/share/applications");

    std::set<std::string> seen;
    std::vector<Found> out;
    for (const auto& dir : dirs) {
        std::error_code ec;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            const fs::path p = it->path();
            if (p.extension() != ".desktop") continue;
            const std::string id = p.filename().string();
            if (!seen.insert(id).second) continue;

            // Flatpak: Exec-nya "flatpak run ...", tapi ada peluncur siap pakai.
            const std::string flat = dir.string();
            const auto at = flat.find("/exports/share/applications");
            if (at != std::string::npos) {
                const fs::path bin = fs::path(flat.substr(0, at)) / "exports/bin" / p.stem();
                std::error_code e2;
                if (fs::exists(bin, e2)) {
                    std::ifstream in(p);
                    std::string line, name;
                    bool hidden = false;
                    while (std::getline(in, line)) {
                        if (name.empty() && line.rfind("Name=", 0) == 0) name = line.substr(5);
                        if (line == "NoDisplay=true") hidden = true;
                    }
                    if (!hidden && !name.empty()) out.push_back({name, bin.string()});
                    continue;
                }
            }
            detail::read_desktop(p, out, skipped);
        }
    }
    return out;
}

}  // namespace app_scan