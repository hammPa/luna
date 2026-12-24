#pragma once

// Data mentah info sistem, tanpa format teks. Pengambil datanya beda per OS
// (sysinfo_posix.hpp); pemformatannya ada di tools/builtin/system/system_info.hpp.
// Nilai memori dan disk dalam byte. total <= 0 berarti tidak terbaca.

#include <string>
#include <vector>

namespace sysinfo {

struct Memory  { double total = 0, avail = 0, swap_total = 0, swap_free = 0; };
struct Load    { bool ok = false; double m1 = 0, m5 = 0, m15 = 0; };
struct Disk    { double total = 0, avail = 0; };       // volume root ("/")
struct Battery { std::string capacity, status; };      // string mentah, bisa kosong
struct Uptime  { bool ok = false; double secs = 0; };

}  // namespace sysinfo

// Antarmuka tiap implementasi (namespace sysinfo):
//   Memory read_memory();  Load read_load();  Disk read_disk();
//   std::vector<Battery> read_batteries();  Uptime read_uptime();
#ifdef _WIN32
#error "Windows belum didukung: sysinfo_win.hpp belum dibuat."
#else
#include "platform/sysinfo_posix.hpp"
#endif