#pragma once

// Satu-satunya tempat yang memilih implementasi proses per OS.
// Antarmuka (argv berbasis std::vector<std::string>, tanpa shell):
//   spawn_detached, program_exists, run_and_wait, run_capture, CaptureResult.
// Versi Windows (process_win.hpp) belum ada; ditulis saat port.

#ifdef _WIN32
#error "Windows belum didukung: process_win.hpp belum dibuat."
#else
#include "platform/process_posix.hpp"
#endif