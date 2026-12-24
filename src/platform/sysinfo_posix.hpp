#pragma once

// Implementasi Linux: /proc, /sys, statvfs. Jangan di-include langsung;
// pakai platform/sysinfo.hpp.

#include <sys/statvfs.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace sysinfo {

inline std::string first_line(const std::string& path) {
    std::ifstream f(path);
    std::string s;
    std::getline(f, s);
    return s;
}

inline Memory read_memory() {
    std::ifstream f("/proc/meminfo");
    Memory m;
    std::string line;
    while (std::getline(f, line)) {
        char key[64];
        unsigned long v = 0;
        if (std::sscanf(line.c_str(), "%63[^:]: %lu", key, &v) != 2) continue;
        const std::string k = key;
        const double bytes = static_cast<double>(v) * 1024.0;   // nilai dalam kB
        if (k == "MemTotal") m.total = bytes;
        else if (k == "MemAvailable") m.avail = bytes;
        else if (k == "SwapTotal") m.swap_total = bytes;
        else if (k == "SwapFree") m.swap_free = bytes;
    }
    return m;
}

inline Load read_load() {
    std::ifstream f("/proc/loadavg");
    Load l;
    if (f >> l.m1 >> l.m5 >> l.m15) l.ok = true;
    return l;
}

inline Disk read_disk() {
    struct statvfs st {};
    Disk d;
    if (statvfs("/", &st) != 0) return d;
    d.total = static_cast<double>(st.f_blocks) * static_cast<double>(st.f_frsize);
    d.avail = static_cast<double>(st.f_bavail) * static_cast<double>(st.f_frsize);
    return d;
}

inline std::vector<Battery> read_batteries() {
    namespace fs = std::filesystem;
    const fs::path dir = "/sys/class/power_supply";
    std::error_code ec;
    std::vector<Battery> out;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (first_line((e.path() / "type").string()) != "Battery") continue;
        out.push_back({first_line((e.path() / "capacity").string()),
                       first_line((e.path() / "status").string())});
    }
    return out;
}

inline Uptime read_uptime() {
    std::ifstream f("/proc/uptime");
    Uptime u;
    if (f >> u.secs) u.ok = true;
    return u;
}

}  // namespace sysinfo