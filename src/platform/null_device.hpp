#pragma once

// Nama perangkat null per OS. Satu-satunya #ifdef untuk ini.
#ifdef _WIN32
inline constexpr const char* kNullDevice = "NUL";
#else
inline constexpr const char* kNullDevice = "/dev/null";
#endif