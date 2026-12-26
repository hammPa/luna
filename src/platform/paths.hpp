#pragma once

// Folder milik Luna per OS.
//   config: Linux ~/.config/luna       Windows %APPDATA%/luna
//   data:   Linux ~/.local/share/luna  Windows %LOCALAPPDATA%/luna
// Kosong = variabel lingkungannya tidak ada.

#include <cstdlib>
#include <filesystem>

namespace paths {

namespace detail {

inline std::filesystem::path env_dir(const char* name) {
    const char* v = std::getenv(name);
    if (v == nullptr) return {};
    const std::filesystem::path p(v);
    return p.is_absolute() ? p : std::filesystem::path();  // relatif diabaikan
}

#ifndef _WIN32
inline std::filesystem::path xdg_dir(const char* xdg, const char* fallback) {
    const auto set = env_dir(xdg);
    if (!set.empty()) return set / "luna";
    const auto home = env_dir("HOME");
    return home.empty() ? std::filesystem::path() : home / fallback / "luna";
}
#endif

}  // namespace detail

inline std::filesystem::path config_dir() {
#ifdef _WIN32
    const auto base = detail::env_dir("APPDATA");
    return base.empty() ? base : base / "luna";
#else
    return detail::xdg_dir("XDG_CONFIG_HOME", ".config");
#endif
}

inline std::filesystem::path data_dir() {
#ifdef _WIN32
    const auto base = detail::env_dir("LOCALAPPDATA");
    return base.empty() ? base : base / "luna";
#else
    return detail::xdg_dir("XDG_DATA_HOME", ".local/share");
#endif
}

}  // namespace paths