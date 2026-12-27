#pragma once

// Implementasi Windows: membaca pintasan (.lnk) di Start Menu. Jangan di-include
// langsung; pakai platform/app_scan.hpp. Aplikasi Microsoft Store tidak terbaca.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shlobj.h>

#include <cstdlib>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace app_scan {

namespace detail {

inline std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                                      nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), &s[0], n,
                        nullptr, nullptr);
    return s;
}

// Baca target pintasan. args = argumen yang tertempel di pintasan.
inline bool read_link(const std::wstring& lnk, std::wstring& target, std::wstring& args) {
    IShellLinkW* link = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW,
                                reinterpret_cast<void**>(&link)))) {
        return false;
    }
    bool ok = false;
    IPersistFile* file = nullptr;
    if (SUCCEEDED(link->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&file)))) {
        wchar_t path[MAX_PATH] = L"";
        wchar_t argbuf[1024] = L"";
        if (SUCCEEDED(file->Load(lnk.c_str(), STGM_READ)) &&
            SUCCEEDED(link->GetPath(path, MAX_PATH, nullptr, 0))) {
            link->GetArguments(argbuf, 1024);
            target = path;
            args = argbuf;
            ok = true;
        }
        file->Release();
    }
    link->Release();
    return ok;
}

}  // namespace detail

inline std::vector<Found> scan(std::size_t& skipped) {
    namespace fs = std::filesystem;
    skipped = 0;
    std::vector<Found> out;

    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    std::set<std::wstring> seen;
    for (const wchar_t* var : {L"APPDATA", L"ProgramData"}) {
        const wchar_t* base = _wgetenv(var);
        if (!base) continue;
        const fs::path root = fs::path(base) / L"Microsoft\\Windows\\Start Menu\\Programs";

        std::error_code ec;
        fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
        for (const fs::recursive_directory_iterator end; !ec && it != end; it.increment(ec)) {
            if (it->path().extension() != L".lnk") continue;

            std::wstring target, args;
            if (!detail::read_link(it->path().wstring(), target, args)) continue;
            if (fs::path(target).extension() != L".exe" && fs::path(target).extension() != L".EXE") {
                continue;
            }
            if (!args.empty()) {
                ++skipped;
                continue;
            }

            // Jangan tawarkan uninstaller (nama pintasan atau nama .exe).
            std::wstring key = it->path().stem().wstring() + L"|" + fs::path(target).stem().wstring();
            for (wchar_t& c : key) c = static_cast<wchar_t>(std::towlower(c));
            if (key.find(L"uninstall") != std::wstring::npos ||
                key.find(L"|unins") != std::wstring::npos) {
                continue;
            }
            if (!seen.insert(target).second) continue;

            std::string run = detail::narrow(target);
            for (char& c : run) {
                if (c == '\\') c = '/';
            }
            out.push_back({detail::narrow(it->path().stem().wstring()), run});
        }
    }
    if (SUCCEEDED(com)) CoUninitialize();
    return out;
}

}  // namespace app_scan