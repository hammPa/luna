#pragma once

// Implementasi Linux. Jangan di-include langsung; pakai platform/path_rules.hpp.

#include <filesystem>
#include <optional>
#include <string>

namespace pathrules {

inline std::optional<std::string> unsafe_reason(const std::string&) { return std::nullopt; }

inline bool component_equal(const std::filesystem::path& a, const std::filesystem::path& b) {
    return a == b;
}

}  // namespace pathrules