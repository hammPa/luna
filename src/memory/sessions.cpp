// Bagian Memory yang mengurus sesi.
#include "memory/memory.hpp"

#include <ctime>

namespace {

// Judul dari pesan pertama: satu baris, maksimal 40 byte, tidak memotong UTF-8.
std::string make_title(const std::string& text) {
    constexpr std::size_t kMax = 40;
    std::string out;
    for (const char c : text) {
        if (c == '\n' || c == '\r') break;
        out += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
    }
    if (out.size() > kMax) {
        std::size_t n = kMax;
        while (n > 0 && (static_cast<unsigned char>(out[n]) & 0xC0) == 0x80) --n;
        out.resize(n);
        out += "...";
    }
    return out.empty() ? "(tanpa judul)" : out;
}

}  // namespace

// Database lama (tanpa sesi) dicadangkan dulu, lalu pesannya masuk "Chat lama".
void Memory::migrate(const std::string& db_path) {
    db_.exec(R"(
        CREATE TABLE IF NOT EXISTS sessions (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            title      TEXT NOT NULL,
            channel    TEXT NOT NULL,
            updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );
    )");

    bool has_column = false;
    {
        SQLite::Statement st(db_, "PRAGMA table_info(messages)");
        while (st.executeStep()) {
            if (st.getColumn(1).getString() == "session_id") has_column = true;
        }
    }
    if (!has_column) {
        SQLite::Statement count(db_, "SELECT COUNT(*) FROM messages");
        count.executeStep();
        if (count.getColumn(0).getInt() > 0 && db_path != ":memory:") {
            SQLite::Statement backup(db_, "VACUUM INTO ?");
            backup.bind(1, db_path + ".bak-" + std::to_string(std::time(nullptr)) + ".db");
            count.reset();
            backup.exec();
        }
        db_.exec("ALTER TABLE messages ADD COLUMN session_id INTEGER NOT NULL DEFAULT 0");
    }

    // session_id 0 = dari versi lama (termasuk bila sempat kembali ke versi lama).
    SQLite::Transaction tx(db_);
    SQLite::Statement orphan(db_, "SELECT 1 FROM messages WHERE session_id = 0 LIMIT 1");
    if (orphan.executeStep()) {
        orphan.reset();
        SQLite::Statement move(db_, "UPDATE messages SET session_id = ? WHERE session_id = 0");
        move.bind(1, insert_session("Chat lama", "local"));
        move.exec();
    }
    tx.commit();
}

std::int64_t Memory::insert_session(const std::string& title, const std::string& channel) {
    SQLite::Statement st(db_, "INSERT INTO sessions (title, channel) VALUES (?, ?)");
    st.bind(1, title);
    st.bind(2, channel);
    st.exec();
    return db_.getLastInsertRowid();
}

bool Memory::session_exists(std::int64_t id) {
    SQLite::Statement st(db_, "SELECT 1 FROM sessions WHERE id = ? AND channel = ?");
    st.bind(1, id);
    st.bind(2, channel_);
    return st.executeStep();
}

void Memory::add_turn(const std::string& user, const std::string& reply) {
    SQLite::Transaction tx(db_);
    // Sesi bisa sudah dihapus oleh instance Luna lain.
    std::int64_t id = current_;
    if (id == 0 || !session_exists(id)) id = insert_session(make_title(user), channel_);

    SQLite::Statement st(db_,
        "INSERT INTO messages (role, content, session_id) VALUES (?, ?, ?)");
    const auto add = [&](const char* role, const std::string& content) {
        st.bind(1, role);
        st.bind(2, content);
        st.bind(3, id);
        st.exec();
        st.reset();
    };
    add("user", user);
    add("assistant", reply);

    SQLite::Statement touch(db_,
        "UPDATE sessions SET updated_at = CURRENT_TIMESTAMP WHERE id = ?");
    touch.bind(1, id);
    touch.exec();
    tx.commit();
    current_ = id;
}

bool Memory::open_session(std::int64_t id) {
    if (!session_exists(id)) return false;
    current_ = id;
    return true;
}

bool Memory::delete_session(std::int64_t id) {
    if (!session_exists(id)) return false;
    SQLite::Transaction tx(db_);
    SQLite::Statement messages(db_, "DELETE FROM messages WHERE session_id = ?");
    messages.bind(1, id);
    messages.exec();
    SQLite::Statement session(db_, "DELETE FROM sessions WHERE id = ?");
    session.bind(1, id);
    session.exec();
    tx.commit();
    if (current_ == id) current_ = 0;
    return true;
}

std::vector<SessionInfo> Memory::list_sessions() {
    SQLite::Statement st(db_, R"(
        SELECT s.id, s.title, s.updated_at,
               (SELECT COUNT(*) FROM messages m WHERE m.session_id = s.id)
        FROM sessions s WHERE s.channel = ?
        ORDER BY s.updated_at DESC, s.id DESC
    )");
    st.bind(1, channel_);

    std::vector<SessionInfo> out;
    while (st.executeStep()) {
        out.push_back({st.getColumn(0).getInt64(), st.getColumn(1).getString(),
                       st.getColumn(2).getString(), st.getColumn(3).getInt()});
    }
    return out;
}