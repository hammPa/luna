#pragma once

// Implementasi Windows. Jangan di-include langsung; pakai platform/env_store.hpp.

#include "platform/process.hpp"  // winproc::to_wide dan windows.h

#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace env_store {

namespace detail {

inline void notify() {
    // Supaya program yang baru dibuka membaca nilai baru tanpa logout.
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        reinterpret_cast<LPARAM>(L"Environment"), SMTO_ABORTIFHUNG, 2000, nullptr);
}

struct Key {
    HKEY h = nullptr;
    Key() {
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Environment", 0, KEY_QUERY_VALUE | KEY_SET_VALUE,
                          &h) != ERROR_SUCCESS) {
            throw std::runtime_error("Tidak bisa membuka environment variable user.");
        }
    }
    ~Key() { RegCloseKey(h); }
    Key(const Key&) = delete;
    Key& operator=(const Key&) = delete;
};

}  // namespace detail

inline std::string target_label() { return "environment variable user Windows"; }

inline bool stored(const std::string& name) {
    detail::Key key;
    return RegQueryValueExW(key.h, winproc::to_wide(name).c_str(), nullptr, nullptr, nullptr,
                            nullptr) == ERROR_SUCCESS;
}

inline std::size_t outside_line(const std::string&) { return 0; }

inline void save(const std::string& name, const std::string& value) {
    detail::Key key;
    const std::wstring wname = winproc::to_wide(name);
    const std::wstring wvalue = winproc::to_wide(value);
    const DWORD bytes = static_cast<DWORD>((wvalue.size() + 1) * sizeof(wchar_t));
    if (RegSetValueExW(key.h, wname.c_str(), 0, REG_SZ,
                       reinterpret_cast<const BYTE*>(wvalue.c_str()), bytes) != ERROR_SUCCESS) {
        throw std::runtime_error("Gagal menyimpan " + name);
    }
    _wputenv_s(wname.c_str(), wvalue.c_str());
    detail::notify();
}

inline void erase(const std::string& name) {
    detail::Key key;
    const std::wstring wname = winproc::to_wide(name);
    const LONG rc = RegDeleteValueW(key.h, wname.c_str());
    if (rc != ERROR_SUCCESS && rc != ERROR_FILE_NOT_FOUND) {
        throw std::runtime_error("Gagal menghapus " + name);
    }
    _wputenv_s(wname.c_str(), L"");
    detail::notify();
}

inline std::string warning() { return ""; }

inline std::string reload_hint() {
    return "Terminal yang sudah terbuka belum berubah: buka terminal baru.";
}

}  // namespace env_store