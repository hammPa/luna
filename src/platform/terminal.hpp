#pragma once

// Terminal dan sinyal. Satu-satunya tempat yang memilih implementasi per OS.
// Antarmuka: stdin_is_tty(), stdout_is_tty(), install_sigint_handler(handler).
// Versi Windows (terminal_win.hpp) belum ada; ditulis saat port.

#ifdef _WIN32
#include "platform/terminal_win.hpp"
#else
#include "platform/terminal_posix.hpp"
#endif