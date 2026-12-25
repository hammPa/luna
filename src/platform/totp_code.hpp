#pragma once

// Kode TOTP 6 digit (30 detik, SHA1) untuk secret base32 pada waktu t.
// Antarmuka tiap implementasi: std::string totp_code(const std::string& secret_b32, std::time_t t);
// Lempar runtime_error bila gagal (pemanggil menganggapnya Error, fail closed).

#ifdef _WIN32
#include "platform/totp_code_win.hpp"
#else
#include "platform/totp_code_posix.hpp"
#endif