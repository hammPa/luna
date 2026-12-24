#pragma once

// Implementasi Windows. Jangan di-include langsung; pakai platform/sysinfo.hpp.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <string>
#include <vector>

namespace sysinfo {

inline Memory read_memory() {
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof ms;
    Memory m;
    if (!GlobalMemoryStatusEx(&ms)) return m;
    m.total = static_cast<double>(ms.ullTotalPhys);
    m.avail = static_cast<double>(ms.ullAvailPhys);
    // Page file = commit limit (RAM + swap): swap diperkirakan dari selisihnya.
    const double st = static_cast<double>(ms.ullTotalPageFile) - m.total;
    const double sf = static_cast<double>(ms.ullAvailPageFile) - m.avail;
    m.swap_total = st > 0 ? st : 0;
    m.swap_free = sf > 0 ? sf : 0;
    return m;
}

// Windows tidak punya load average. ok=false -> "CPU: beban tidak terbaca".
inline Load read_load() { return Load{}; }

inline Disk read_disk() {
    Disk d;
    wchar_t win[MAX_PATH];
    const UINT n = GetWindowsDirectoryW(win, MAX_PATH);
    if (n < 3 || n >= MAX_PATH) return d;
    win[3] = L'\0';   // akar drive sistem, mis. "C:\"
    ULARGE_INTEGER avail{}, total{}, freeb{};
    if (!GetDiskFreeSpaceExW(win, &avail, &total, &freeb)) return d;
    d.total = static_cast<double>(total.QuadPart);
    d.avail = static_cast<double>(avail.QuadPart);
    return d;
}

inline std::vector<Battery> read_batteries() {
    std::vector<Battery> out;
    SYSTEM_POWER_STATUS s{};
    if (!GetSystemPowerStatus(&s)) return out;
    if (s.BatteryFlag == 255 || (s.BatteryFlag & 128)) return out;   // tidak ada baterai
    Battery b;
    if (s.BatteryLifePercent <= 100) b.capacity = std::to_string(s.BatteryLifePercent);
    if (s.BatteryFlag & 8) b.status = "Charging";
    else if (s.ACLineStatus == 1) b.status = (s.BatteryLifePercent == 100 ? "Full" : "Not charging");
    else b.status = "Discharging";
    out.push_back(b);
    return out;
}

inline Uptime read_uptime() {
    Uptime u;
    u.secs = static_cast<double>(GetTickCount64()) / 1000.0;
    u.ok = true;
    return u;
}

}  // namespace sysinfo