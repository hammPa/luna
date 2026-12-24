#pragma once

// Implementasi Windows. Jangan di-include langsung; pakai platform/terminal.hpp.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <csignal>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

// GetConsoleMode hanya berhasil untuk konsol sungguhan. _isatty tidak dipakai,
// karena ia juga mengembalikan true untuk perangkat NUL.
inline bool handle_is_console(DWORD which) {
    HANDLE h = GetStdHandle(which);
    DWORD mode = 0;
    return h != nullptr && h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode) != 0;
}

inline bool stdin_is_tty()  { return handle_is_console(STD_INPUT_HANDLE); }
inline bool stdout_is_tty() { return handle_is_console(STD_OUTPUT_HANDLE); }

// Konsol UTF-8 + mode VT (kode ANSI untuk warna CLI dan markdown).
inline void init_terminal() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (out != nullptr && out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}

// Windows tidak punya sigaction. Handler dijalankan CRT di thread lain, dan
// pembacaan konsol yang sedang memblok belum tentu terputus. Belum diuji.
inline void install_sigint_handler(void (*handler)(int)) {
    std::signal(SIGINT, handler);
}