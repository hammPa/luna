#pragma once

// Mencari aplikasi terpasang, dipakai doctor. Antarmuka (namespace app_scan):
//   struct Found { std::string name, run; };
//   std::vector<Found> scan(std::size_t& skipped);
//       skipped = jumlah aplikasi yang dilewati karena butuh argumen

#include <string>

namespace app_scan {

struct Found {
    std::string name;  // nama tampilan
    std::string run;   // nama program atau path absolut
};

}  // namespace app_scan

#ifdef _WIN32
#include "platform/app_scan_win.hpp"
#else
#include "platform/app_scan_posix.hpp"
#endif