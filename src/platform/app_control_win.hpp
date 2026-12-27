#pragma once

// Implementasi Windows. Jangan di-include langsung; pakai platform/app_control.hpp.

#include "platform/process.hpp"
#include <shellapi.h>
#include <tlhelp32.h>

#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <thread>

namespace app_control {

namespace detail {

// PID proses pertama bernama `image` (huruf besar/kecil diabaikan), 0 kalau tidak ada.
inline DWORD find_pid(const std::wstring& image) {
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) throw std::runtime_error("Gagal membaca daftar proses.");
    PROCESSENTRY32W e{};
    e.dwSize = sizeof(e);
    DWORD pid = 0;
    for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e)) {
        if (lstrcmpiW(e.szExeFile, image.c_str()) == 0) {
            pid = e.th32ProcessID;
            break;
        }
    }
    CloseHandle(snap);
    return pid;
}

// Path lengkap .exe milik proses, kosong kalau tidak bisa dibaca.
inline std::string exe_path(DWORD pid) {
    const HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return "";
    wchar_t buf[32768];
    DWORD len = 32768;
    const BOOL ok = QueryFullProcessImageNameW(h, 0, buf, &len);
    CloseHandle(h);
    if (!ok) return "";
    return std::filesystem::path(std::wstring(buf, len)).u8string();
}

}  // namespace detail

inline std::string close_app(const std::string& app_name, const std::string& proc) {
    // Nama proses Windows memakai ekstensi (notepad.exe); tambahkan bila belum ada.
    std::string image = proc;
    if (image.size() < 4 || lstrcmpiA(image.c_str() + image.size() - 4, ".exe") != 0) {
        image += ".exe";
    }
    const std::wstring wimage = winproc::to_wide(image);
    if (lstrcmpiW(wimage.c_str(), L"explorer.exe") == 0) {
        return "Explorer tidak ditutup: itu juga menjalankan taskbar dan desktop.";
    }

    const DWORD pid = detail::find_pid(wimage);
    if (pid == 0) return "Aplikasi '" + app_name + "' sedang tidak berjalan.";

    int tries = 10;  // x 300 ms
    if (lstrcmpiW(wimage.c_str(), L"steam.exe") == 0) {
        // Steam mengabaikan taskkill; pakai perintah keluarnya sendiri.
        const std::string exe = detail::exe_path(pid);
        if (exe.empty()) throw std::runtime_error("Path steam.exe tidak bisa dibaca.");
        spawn_detached({exe, "-shutdown"});
        tries = 50;  // Steam butuh waktu lebih lama untuk keluar
    } else {
        // Tanpa /F: hanya meminta tutup, pekerjaan tidak dibuang paksa.
        const int rc = run_and_wait({"taskkill", "/IM", image});
        if (rc != 0) {
            throw std::runtime_error("taskkill gagal (kode " + std::to_string(rc) + ").");
        }
    }

    for (int i = 0; i < tries; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        if (detail::find_pid(wimage) == 0) return "Aplikasi '" + app_name + "' sudah ditutup.";
    }
    return "Permintaan tutup dikirim ke '" + app_name + "', tapi masih berjalan.";
}

inline std::string open_url(const std::string& url) {
    // ShellExecuteW, bukan cmd /c start: tanpa shell, jadi & dan ^ di URL aman.
    const std::wstring wurl = winproc::to_wide(url);
    const HINSTANCE r = ShellExecuteW(nullptr, L"open", wurl.c_str(),
                                      nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32) {
        throw std::runtime_error("Gagal membuka URL (kode " +
                                 std::to_string(reinterpret_cast<INT_PTR>(r)) + ").");
    }
    return "Berhasil membuka " + url + " di browser.";
}

}  // namespace app_control