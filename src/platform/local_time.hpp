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


// Waktu UTC yang aman antar-thread (gmtime_r di POSIX, gmtime_s di Windows).
inline std::tm utc_time(std::time_t t) {
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    return tm;
}