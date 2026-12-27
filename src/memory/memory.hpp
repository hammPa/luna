#pragma once

#include "llm/llm_types.hpp"

#include <SQLiteCpp/SQLiteCpp.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct SessionInfo {
    std::int64_t id;
    std::string title;
    std::string updated_at;   // UTC, "YYYY-MM-DD HH:MM:SS"
    int messages;
};

// Pesan selalu milik satu sesi. Fakta berlaku untuk semua sesi.
class Memory {
public:
    // Buka (atau buat) database dan pastikan tabel ada.
    // Lempar SQLite::Exception (turunan std::runtime_error) jika gagal.
    // channel memisahkan daftar sesi: "local" (TUI/CLI) atau "telegram".
    explicit Memory(const std::string& db_path, const std::string& channel = "local");

    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;

    // Simpan satu giliran. Sesi baru dibuat di sini (sesi kosong tidak disimpan).
    void add_turn(const std::string& user, const std::string& reply);

    // N pesan terakhir sesi aktif, urut dari yang lama ke yang baru.
    std::vector<Message> load_recent(std::size_t limit);

    // Simpan fakta. Kunci yang sama menimpa nilai lama.
    void set_fact(const std::string& key, const std::string& value);

    std::vector<std::pair<std::string, std::string>> all_facts();

    // Hapus pesan sesi aktif beserta sesinya.
    void clear_messages();

    std::int64_t current_session() const { return current_; }   // 0 = sesi baru
    void new_session() { current_ = 0; }
    bool open_session(std::int64_t id);     // false = tidak ada
    bool delete_session(std::int64_t id);   // false = tidak ada
    std::vector<SessionInfo> list_sessions();

private:
    void migrate(const std::string& db_path);
    std::int64_t insert_session(const std::string& title, const std::string& channel);
    bool session_exists(std::int64_t id);

    SQLite::Database db_;
    std::string channel_;
    std::int64_t current_ = 0;
};