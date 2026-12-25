#pragma once

// Aturan path per OS. Antarmuka (namespace pathrules):
//   std::optional<std::string> unsafe_reason(const std::string& user_path);
//       alasan penolakan untuk string path mentah dari model, atau nullopt
//   bool component_equal(const std::filesystem::path& a, const std::filesystem::path& b);
//       perbandingan satu komponen path (peka huruf di POSIX, tidak di Windows)

#ifdef _WIN32
#include "platform/path_rules_win.hpp"
#else
#include "platform/path_rules_posix.hpp"
#endif