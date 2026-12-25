#pragma once

// Implementasi Linux. Jangan di-include langsung; pakai platform/terminal.hpp.

#include <unistd.h>

#include <csignal>

inline bool stdin_is_tty()  { return isatty(STDIN_FILENO) != 0; }
inline bool stdout_is_tty() { return isatty(STDOUT_FILENO) != 0; }

// Pasang handler SIGINT TANPA SA_RESTART, supaya panggilan yang memblok
// (read saat menunggu input, curl) terputus oleh Ctrl+C.
inline void install_sigint_handler(void (*handler)(int)) {
    struct sigaction sa {};
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;                  // tanpa SA_RESTART
    sigaction(SIGINT, &sa, nullptr);
}

inline void init_terminal() {}   // Linux: tidak perlu apa-apa