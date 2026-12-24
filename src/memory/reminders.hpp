#pragma once

// Pengingat: teks + waktu, disimpan di SQLite. Saat jatuh tempo, UI menampilkannya
// tanpa memanggil model. Memakai koneksi dan mutex sendiri, jadi thread kerja,
// thread UI, dan ticker tidak berebut koneksi dengan Memory.

#include <SQLiteCpp/SQLiteCpp.h>

#include "platform/local_time.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

struct Reminder {
    std::int64_t id = 0;
    std::int64_t due = 0;   // detik sejak epoch
    std::string text;
};

inline std::int64_t reminder_now() {
    return static_cast<std::int64_t>(
        std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
}

// Waktu lokal: "HH:MM" atau "YYYY-MM-DD HH:MM".
inline std::string reminder_local(std::int64_t t, bool with_date) {
    const std::time_t tt = static_cast<std::time_t>(t);
    const std::tm tm = local_time(tt);
    char buf[32];
    std::strftime(buf, sizeof buf, with_date ? "%Y-%m-%d %H:%M" : "%H:%M", &tm);
    return buf;
}

// Selisih detik -> "2 jam 5 menit".
inline std::string reminder_in(std::int64_t secs) {
    if (secs < 60) return "kurang dari semenit";
    const std::int64_t m = secs / 60;
    const std::int64_t d = m / 1440;
    const std::int64_t h = (m % 1440) / 60;
    const std::int64_t mi = m % 60;
    std::string s;
    if (d) s += std::to_string(d) + " hari ";
    if (h) s += std::to_string(h) + " jam ";
    if (mi) s += std::to_string(mi) + " menit";
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

// Teks yang ditampilkan saat pengingat berbunyi. Terlambat > 90 dtk = terlewat.
inline std::string format_reminder(const Reminder& r, std::int64_t now) {
    std::string out = "⏰ " + r.text;
    if (now - r.due > 90) out += " (terlewat, seharusnya " + reminder_local(r.due, true) + ")";
    return out;
}

class Reminders {
public:
    static constexpr std::size_t kMaxPending = 100;

    explicit Reminders(const std::string& db_path)
        : db_(db_path, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE, 2000) {
        db_.exec(R"(
            CREATE TABLE IF NOT EXISTS reminders (
                id         INTEGER PRIMARY KEY AUTOINCREMENT,
                text       TEXT NOT NULL,
                due_at     INTEGER NOT NULL,
                created_at INTEGER NOT NULL,
                status     TEXT NOT NULL DEFAULT 'pending'
            );
            CREATE INDEX IF NOT EXISTS idx_reminders_due ON reminders (status, due_at);
        )");
    }

    Reminders(const Reminders&) = delete;
    Reminders& operator=(const Reminders&) = delete;

    // Mengembalikan id. Lempar runtime_error bila sudah terlalu banyak.
    std::int64_t add(const std::string& text, std::int64_t due) {
        std::lock_guard<std::mutex> lk(mu_);
        SQLite::Statement cnt(db_, "SELECT COUNT(*) FROM reminders WHERE status = 'pending'");
        cnt.executeStep();
        if (cnt.getColumn(0).getInt64() >= static_cast<std::int64_t>(kMaxPending)) {
            throw std::runtime_error("terlalu banyak pengingat menunggu (maks " +
                                     std::to_string(kMaxPending) + ")");
        }
        SQLite::Statement st(
            db_, "INSERT INTO reminders (text, due_at, created_at) VALUES (?, ?, ?)");
        st.bind(1, text);
        st.bind(2, due);
        st.bind(3, reminder_now());
        st.exec();
        return db_.getLastInsertRowid();
    }

    // Yang masih menunggu, urut waktu.
    std::vector<Reminder> pending() {
        std::lock_guard<std::mutex> lk(mu_);
        SQLite::Statement st(db_,
            "SELECT id, due_at, text FROM reminders WHERE status = 'pending' "
            "ORDER BY due_at, id");
        std::vector<Reminder> out;
        while (st.executeStep()) out.push_back(row(st));
        return out;
    }

    // true = ada yang dibatalkan (hanya yang masih menunggu).
    bool cancel(std::int64_t id) {
        std::lock_guard<std::mutex> lk(mu_);
        SQLite::Statement st(db_,
            "UPDATE reminders SET status = 'cancelled' WHERE id = ? AND status = 'pending'");
        st.bind(1, id);
        return st.exec() > 0;
    }

    // Ambil yang jatuh tempo dan tandai sudah berbunyi. Mutex menjamin tidak ada
    // pengingat yang berbunyi dua kali.
    std::vector<Reminder> take_due(std::int64_t now) {
        std::lock_guard<std::mutex> lk(mu_);
        std::vector<Reminder> out;
        {
            SQLite::Statement st(db_,
                "SELECT id, due_at, text FROM reminders WHERE status = 'pending' "
                "AND due_at <= ? ORDER BY due_at, id");
            st.bind(1, now);
            while (st.executeStep()) out.push_back(row(st));
        }
        for (const auto& r : out) {
            SQLite::Statement up(db_, "UPDATE reminders SET status = 'fired' WHERE id = ?");
            up.bind(1, r.id);
            up.exec();
        }
        return out;
    }

private:
    static Reminder row(SQLite::Statement& st) {
        Reminder r;
        r.id = st.getColumn(0).getInt64();
        r.due = st.getColumn(1).getInt64();
        r.text = st.getColumn(2).getString();
        return r;
    }

    std::mutex mu_;
    SQLite::Database db_;
};