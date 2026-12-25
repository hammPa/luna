#pragma once

// Implementasi Linux: oathtool lewat run_capture. Jangan di-include langsung.

#include "platform/local_time.hpp"
#include "platform/process.hpp"
#include "utils/string_utils.hpp"

#include <ctime>
#include <stdexcept>
#include <string>

inline std::string totp_code(const std::string& secret, std::time_t t) {
    const std::tm tm_buf = utc_time(t);
    char ts[40];
    if (std::strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S UTC", &tm_buf) == 0) {
        throw std::runtime_error("Gagal memformat waktu");
    }
    CaptureResult r = run_capture({"oathtool", "--totp", "-b", "--now", ts, "-"},
                                  secret + "\n");
    if (r.exit_code != 0) {
        throw std::runtime_error("oathtool gagal (kode " + std::to_string(r.exit_code) + ")");
    }
    return trim(r.out);
}