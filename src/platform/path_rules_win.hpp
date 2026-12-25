#pragma once

// Implementasi Windows. Jangan di-include langsung; pakai platform/path_rules.hpp.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cctype>
#include <filesystem>
#include <optional>
#include <string>

namespace pathrules {

inline std::optional<std::string> unsafe_reason(const std::string& s) {
    static const char* const kReserved[] = {
        "CON", "PRN", "AUX", "NUL",
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"};

    if (s.rfind("\\\\", 0) == 0 || s.rfind("//", 0) == 0) {
        return "path jaringan atau perangkat (diawali \\\\ atau //) tidak diizinkan";
    }

    // Huruf drive "C:" di awal boleh; ':' di tempat lain tidak.
    std::size_t start = 0;
    if (s.size() >= 2 && s[1] == ':') {
        if (!std::isalpha(static_cast<unsigned char>(s[0]))) return "huruf drive tidak valid";
        start = 2;
    }

    std::string cur;
    for (std::size_t i = start; i <= s.size(); ++i) {
        const char c = i < s.size() ? s[i] : '/';   // penutup komponen terakhir
        if (c == '/' || c == '\\') {
            if (!cur.empty() && cur != "." && cur != "..") {
                if (cur.back() == '.' || cur.back() == ' ') {
                    return "nama tidak boleh berakhir dengan titik atau spasi";
                }
                std::string stem = cur.substr(0, cur.find('.'));
                while (!stem.empty() && stem.back() == ' ') stem.pop_back();
                for (char& ch : stem) {
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                }
                for (const char* r : kReserved) {
                    if (stem == r) return "nama perangkat Windows (" + std::string(r) + ") tidak diizinkan";
                }
            }
            cur.clear();
            continue;
        }
        if (static_cast<unsigned char>(c) < 0x20 || c == ':' || c == '<' || c == '>' ||
            c == '"' || c == '|' || c == '?' || c == '*') {
            return "mengandung karakter yang tidak diizinkan di Windows";
        }
        cur += c;
    }
    return std::nullopt;
}

// Windows tidak peka huruf besar-kecil.
inline bool component_equal(const std::filesystem::path& a, const std::filesystem::path& b) {
    const std::wstring& x = a.native();
    const std::wstring& y = b.native();
    if (x.empty() || y.empty()) return x == y;
    return CompareStringOrdinal(x.c_str(), static_cast<int>(x.size()),
                                y.c_str(), static_cast<int>(y.size()), TRUE) == CSTR_EQUAL;
}

}  // namespace pathrules