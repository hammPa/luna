#pragma once

// "luna config.json doctor": wizard memilih aplikasi terpasang lalu menulisnya ke "apps".
// Hanya dijalankan pengguna dari terminal. SENGAJA bukan tool, supaya model tidak
// bisa mendaftarkan program sendiri.

#include <string>

int run_doctor(const std::string& config_path);