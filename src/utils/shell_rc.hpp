#pragma once

// Baca dan ubah `export NAMA=nilai` di isi file rc (zsh/bash). Hanya olah teks.
// Baris yang sudah ada diedit di tempatnya; blok luna hanya untuk key yang belum ada.

#include <cstddef>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace shell_rc {

inline constexpr const char* kBegin = "# >>> luna >>>";
inline constexpr const char* kEnd = "# <<< luna <<<";

inline bool valid_name(const std::string& n) {
    static const std::regex re("[A-Za-z_][A-Za-z0-9_]*");
    return std::regex_match(n, re);
}

inline std::vector<std::string> split(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) out.push_back(line);
    return out;
}

inline std::string join(const std::vector<std::string>& lines) {
    std::string out;
    for (const auto& l : lines) out += l + '\n';
    return out;
}

inline std::string quote(const std::string& v) {
    std::string out = "'";
    for (char c : v) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    return out + "'";
}

struct Assign {
    std::size_t index;    // indeks baris (mulai 0)
    std::string prefix;   // indentasi + "export "
    std::string comment;  // komentar di ujung baris
    bool simple;          // satu nilai saja, aman ditulis ulang
    bool indented;        // mungkin di dalam if atau fungsi
};

inline std::vector<Assign> find(const std::vector<std::string>& lines, const std::string& name) {
    if (!valid_name(name)) throw std::runtime_error("Nama variabel tidak valid: " + name);
    const std::regex head("^(\\s*)((?:export\\s+)?)" + name + "=(.*)$");
    // Nilai berupa rangkaian potongan berkutip atau polos, boleh diikuti komentar.
    static const std::regex value(
        R"(^(?:'[^']*'|\\'|"[^"\\`]*"|[^\s;'"`&|<>()\\])*(\s+#.*)?\s*$)");

    std::vector<Assign> out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::smatch m;
        if (!std::regex_match(lines[i], m, head)) continue;
        const std::string rest = m[3].str();
        std::smatch v;
        const bool simple = std::regex_match(rest, v, value);
        out.push_back({i, m[1].str() + m[2].str(), simple ? v[1].str() : "", simple,
                       m[1].length() > 0});
    }
    return out;
}

inline bool in_block(const std::vector<std::string>& lines, std::size_t index) {
    bool inside = false;
    for (std::size_t i = 0; i < index; ++i) {
        if (lines[i] == kBegin) inside = true;
        if (lines[i] == kEnd) inside = false;
    }
    return inside;
}

inline std::string set(const std::string& text, const std::string& name, const std::string& value) {
    if (value.find_first_of(std::string("\n\r\0", 3)) != std::string::npos) {
        throw std::runtime_error("Nilai tidak boleh lebih dari satu baris.");
    }
    auto lines = split(text);
    const auto found = find(lines, name);
    if (!found.empty()) {
        const Assign& a = found.back();  // yang terakhir yang berlaku
        if (!a.simple) {
            throw std::runtime_error("Baris " + std::to_string(a.index + 1) +
                                     " terlalu rumit untuk diubah otomatis. Edit manual.");
        }
        const bool keeps_export = a.prefix.find("export") != std::string::npos;
        const bool block = in_block(lines, a.index);
        // Tanpa 'export', Luna tidak akan melihat nilainya.
        lines[a.index] = a.prefix + (keeps_export || block ? "" : "export ") + name + "=" +
                         quote(value) + a.comment;
        return join(lines);
    }

    const std::string added = "export " + name + "=" + quote(value);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i] == kEnd) {
            lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(i), added);
            return join(lines);
        }
    }
    if (!lines.empty() && !lines.back().empty()) lines.push_back("");
    lines.insert(lines.end(), {kBegin, added, kEnd});
    return join(lines);
}

inline std::string remove(const std::string& text, const std::string& name) {
    auto lines = split(text);
    const auto found = find(lines, name);
    for (const auto& a : found) {
        if (!a.simple || a.indented) {
            throw std::runtime_error("Baris " + std::to_string(a.index + 1) +
                                     " tidak aman dihapus otomatis. Hapus manual.");
        }
    }
    for (auto it = found.rbegin(); it != found.rend(); ++it) {
        lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(it->index));
    }
    for (std::size_t i = 0; i + 1 < lines.size(); ++i) {  // buang blok kosong
        if (lines[i] == kBegin && lines[i + 1] == kEnd) {
            const auto first = lines.begin() + static_cast<std::ptrdiff_t>(i);
            lines.erase(first, first + 2);
            break;
        }
    }
    return join(lines);
}

}  // namespace shell_rc