#pragma once

// Simpan secret sebagai variabel environment permanen milik user.
// Linux: ~/.zshrc atau ~/.bashrc. Windows: HKCU\Environment.

#ifdef _WIN32
#include "platform/env_store_win.hpp"
#else
#include "platform/env_store_posix.hpp"
#endif