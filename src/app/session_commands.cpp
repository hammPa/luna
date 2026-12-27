#include "app/session_commands.hpp"

#include <ostream>
#include <sstream>

namespace {

// -1 = bukan nomor yang sah.
std::int64_t parse_id(const std::string& s) {
    if (s.empty() || s.size() > 12 || s.find_first_not_of("0123456789") != std::string::npos) {
        return -1;
    }
    return std::stoll(s);
}

void list(Memory& memory, std::ostream& out) {
    const auto all = memory.list_sessions();
    if (all.empty()) {
        out << "(belum ada sesi tersimpan)\n\n";
        return;
    }
    for (const auto& s : all) {
        out << (s.id == memory.current_session() ? "* " : "  ") << s.id << ". " << s.title
            << " (" << s.messages << " pesan)\n";
    }
    out << "\nBuka: /session nomor\n\n";
}

}  // namespace

bool handle_session_command(const std::string& line, Memory& memory, ChatSession& session,
                            std::ostream& out, const ConfirmFn& confirm) {
    std::istringstream in(line);
    std::string cmd, a, b, extra;
    in >> cmd >> a >> b >> extra;
    if (cmd != "/new" && cmd != "/session") return false;

    try {
        if (cmd == "/new" && a.empty()) {
            session.new_session();
            out << "Sesi baru.\n\n";
        } else if (cmd == "/session" && a.empty()) {
            list(memory, out);
        } else if (cmd == "/session" && b.empty() && parse_id(a) >= 0) {
            if (session.open_session(parse_id(a))) {
                out << "Membuka sesi " << a << " (" << session.history_size()
                    << " pesan dimuat).\n\n";
            } else {
                out << "Sesi tidak ada: " << a << "\n\n";
            }
        } else if (cmd == "/session" && a == "delete" && parse_id(b) >= 0 && extra.empty()) {
            if (!confirm) {
                out << "Hapus sesi tidak tersedia di sini.\n\n";
            } else if (!confirm("Hapus sesi " + b + " beserta isinya?")) {
                out << "Batal.\n\n";
            } else {
                out << (session.delete_session(parse_id(b)) ? "Sesi dihapus.\n\n"
                                                            : "Sesi tidak ada.\n\n");
            }
        } else {
            out << "Format: /new, /session, /session nomor, /session delete nomor\n\n";
        }
    } catch (const std::exception& e) {
        out << "Gagal: " << e.what() << '\n';
    }
    return true;
}