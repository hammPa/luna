#pragma once

// Implementasi Windows. Jangan di-include langsung; pakai platform/process.hpp.
// Tanpa shell: argv digabung jadi satu command line dengan aturan quoting
// CommandLineToArgvW, lalu CreateProcessW.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace winproc {

inline std::wstring to_wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(),
                                      static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) throw std::runtime_error("Argumen bukan UTF-8 yang valid.");
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(),
                        static_cast<int>(s.size()), &w[0], n);
    return w;
}

// Aturan CommandLineToArgvW: bungkus dengan "..." bila perlu; backslash yang
// mendahului " digandakan, " diberi \; backslash di ujung digandakan.
inline std::wstring quote_arg(const std::wstring& a) {
    if (!a.empty() && a.find_first_of(L" \t\n\v\"") == std::wstring::npos) return a;
    std::wstring out = L"\"";
    std::size_t bs = 0;
    for (wchar_t c : a) {
        if (c == L'\\') {
            ++bs;
        } else if (c == L'"') {
            out.append(bs * 2 + 1, L'\\');
            out += L'"';
            bs = 0;
        } else {
            out.append(bs, L'\\');
            out += c;
            bs = 0;
        }
    }
    out.append(bs * 2, L'\\');
    out += L'"';
    return out;
}

inline std::wstring command_line(const std::vector<std::string>& argv) {
    std::wstring cl;
    for (std::size_t i = 0; i < argv.size(); ++i) {
        if (i) cl += L' ';
        cl += quote_arg(to_wide(argv[i]));
    }
    return cl;
}

// Folder kerja tidak boleh dicari lebih dulu (pembajakan .exe).
inline void safe_search() {
    static const bool done = [] {
        SetSearchPathMode(BASE_SEARCH_PATH_ENABLE_SAFE_SEARCHMODE);
        SetEnvironmentVariableW(L"NoDefaultCurrentDirectoryInExePath", L"1");
        return true;
    }();
    (void)done;
}

inline void check_argv(const std::vector<std::string>& argv) {
    if (argv.empty() || argv[0].empty()) throw std::runtime_error("Perintah kosong.");
}

inline HANDLE open_nul(bool write) {
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof sa;
    sa.bInheritHandle = TRUE;
    return CreateFileW(L"NUL", write ? GENERIC_WRITE : GENERIC_READ,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL, nullptr);
}

inline void close_if(HANDLE& h) {
    if (h != nullptr && h != INVALID_HANDLE_VALUE) CloseHandle(h);
    h = nullptr;
}

}  // namespace winproc

// Jalankan tanpa shell dan tanpa menunggu.
inline void spawn_detached(const std::vector<std::string>& argv) {
    winproc::check_argv(argv);
    winproc::safe_search();
    std::wstring cl = winproc::command_line(argv);   // CreateProcessW boleh mengubahnya

    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, &cl[0], nullptr, nullptr, FALSE,
                        DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP | CREATE_UNICODE_ENVIRONMENT,
                        nullptr, nullptr, &si, &pi)) {
        throw std::runtime_error("Gagal memulai proses (kode " +
                                 std::to_string(GetLastError()) + ").");
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}

// Cari program di PATH (tanpa shell). true kalau ada.
inline bool program_exists(const std::string& name) {
    if (name.empty()) return false;
    winproc::safe_search();
    std::wstring w;
    try { w = winproc::to_wide(name); } catch (const std::exception&) { return false; }
    if (w.find_first_of(L"\\/") != std::wstring::npos) {
        const DWORD a = GetFileAttributesW(w.c_str());
        return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
    }
    wchar_t buf[MAX_PATH];
    return SearchPathW(nullptr, w.c_str(), L".exe", MAX_PATH, buf, nullptr) != 0;
}

// Jalankan tanpa shell, tunggu selesai, kembalikan exit code. stdio dibuang.
inline int run_and_wait(const std::vector<std::string>& argv) {
    winproc::check_argv(argv);
    winproc::safe_search();
    std::wstring cl = winproc::command_line(argv);

    HANDLE nul_in = winproc::open_nul(false);
    HANDLE nul_out = winproc::open_nul(true);
    if (nul_in == INVALID_HANDLE_VALUE || nul_out == INVALID_HANDLE_VALUE) {
        if (nul_in != INVALID_HANDLE_VALUE) CloseHandle(nul_in);
        if (nul_out != INVALID_HANDLE_VALUE) CloseHandle(nul_out);
        throw std::runtime_error("Gagal membuka NUL.");
    }

    STARTUPINFOW si{};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = nul_in;
    si.hStdOutput = nul_out;
    si.hStdError = nul_out;
    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessW(nullptr, &cl[0], nullptr, nullptr, TRUE,
                                   CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT,
                                   nullptr, nullptr, &si, &pi);
    const DWORD err = GetLastError();
    CloseHandle(nul_in);
    CloseHandle(nul_out);
    if (!ok) throw std::runtime_error("Gagal memulai proses (kode " + std::to_string(err) + ").");

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    const BOOL got = GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (!got) throw std::runtime_error("GetExitCodeProcess gagal.");
    return static_cast<int>(code);
}

struct CaptureResult {
    int exit_code = -1;
    std::string out;
};

// Jalankan tanpa shell. stdin_data ditulis ke stdin, stdout ditangkap.
// Hanya untuk data kecil (stdin_data dan output dibatasi).
inline CaptureResult run_capture(const std::vector<std::string>& argv,
                                 const std::string& stdin_data = "",
                                 std::size_t max_out = 64 * 1024) {
    winproc::check_argv(argv);
    if (stdin_data.size() > 64 * 1024) throw std::runtime_error("Input terlalu besar.");
    winproc::safe_search();
    std::wstring cl = winproc::command_line(argv);

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof sa;
    sa.bInheritHandle = TRUE;

    HANDLE in_r = nullptr, in_w = nullptr, out_r = nullptr, out_w = nullptr;
    HANDLE nul_err = INVALID_HANDLE_VALUE;
    auto cleanup = [&] {
        winproc::close_if(in_r); winproc::close_if(in_w);
        winproc::close_if(out_r); winproc::close_if(out_w);
        if (nul_err != INVALID_HANDLE_VALUE) { CloseHandle(nul_err); nul_err = INVALID_HANDLE_VALUE; }
    };

    if (!CreatePipe(&in_r, &in_w, &sa, 0) || !CreatePipe(&out_r, &out_w, &sa, 0)) {
        cleanup();
        throw std::runtime_error("pipe gagal.");
    }
    // Ujung milik Luna tidak boleh diwarisi anak.
    SetHandleInformation(in_w, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(out_r, HANDLE_FLAG_INHERIT, 0);
    nul_err = winproc::open_nul(true);
    if (nul_err == INVALID_HANDLE_VALUE) { cleanup(); throw std::runtime_error("Gagal membuka NUL."); }

    STARTUPINFOW si{};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = in_r;
    si.hStdOutput = out_w;
    si.hStdError = nul_err;
    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessW(nullptr, &cl[0], nullptr, nullptr, TRUE,
                                   CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT,
                                   nullptr, nullptr, &si, &pi);
    const DWORD err = GetLastError();
    // Induk menutup ujung yang bukan miliknya.
    winproc::close_if(in_r);
    winproc::close_if(out_w);
    if (nul_err != INVALID_HANDLE_VALUE) { CloseHandle(nul_err); nul_err = INVALID_HANDLE_VALUE; }
    if (!ok) { cleanup(); throw std::runtime_error("Gagal memulai proses (kode " + std::to_string(err) + ")."); }

    std::size_t written = 0;
    while (written < stdin_data.size()) {
        DWORD n = 0;
        if (!WriteFile(in_w, stdin_data.data() + written,
                       static_cast<DWORD>(stdin_data.size() - written), &n, nullptr) || n == 0) break;
        written += n;
    }
    winproc::close_if(in_w);   // EOF untuk anak

    CaptureResult res;
    char buf[1024];
    while (true) {
        DWORD n = 0;
        if (!ReadFile(out_r, buf, sizeof buf, &n, nullptr) || n == 0) break;
        if (res.out.size() + n > max_out) break;
        res.out.append(buf, n);
    }
    winproc::close_if(out_r);

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    res.exit_code = GetExitCodeProcess(pi.hProcess, &code) ? static_cast<int>(code) : -1;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    cleanup();
    return res;
}