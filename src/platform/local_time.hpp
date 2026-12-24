#pragma once

#include <ctime>

// Waktu lokal yang aman antar-thread. Satu-satunya tempat yang tahu beda
// POSIX dan Windows: localtime_r (POSIX) vs localtime_s (Windows, argumen terbalik).
inline std::tm local_time(std::time_t t) {
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    return tm;
}