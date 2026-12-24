#pragma once

// Antarmuka tiap implementasi (namespace app_control):
//   std::string close_app(const std::string& app_name, const std::string& process_name);

#include <string>

#ifdef _WIN32
#include "platform/app_control_win.hpp"
#else
#include "platform/app_control_posix.hpp"
#endif