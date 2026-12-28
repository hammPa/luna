#include "helpers.hpp"
#include "memory/memory.hpp"

#include <doctest.h>

TEST_CASE("Memory: sesi baru disimpan saat balasan pertama") {
    Memory m(":memory:");
    CHECK(m.current_session() == 0);
    CHECK(m.list_sessions().empty());
    CHECK(m.load_recent(20).empty());

    m.add_turn("halo", "hai");
    CHECK(m.current_session() != 0);
    REQUIRE(m.list_sessions().size() == 1);
    CHECK(m.list_sessions()[0].messages == 2);
}

TEST_CASE("Memory: load_recent mengambil yang terbaru, urut lama ke baru") {
    Memory m(":memory:");
    m.add_turn("satu", "1");
    m.add_turn("dua", "2");

    const auto msgs = m.load_recent(3);
    REQUIRE(msgs.size() == 3);
    CHECK(msgs[0].content == "1");
    CHECK(msgs[1].content == "dua");
    CHECK(msgs[2].content == "2");
    CHECK(m.load_recent(0).empty());
}

TEST_CASE("Memory: judul panjang tidak memotong UTF-8") {
    Memory m(":memory:");
    // 39 byte, lalu karakter 2 byte yang melintasi batas 40.
    const std::string head(39, 'a');
    m.add_turn(head + "\xC3\xA9 lanjutan\nbaris dua", "ok");
    CHECK(m.list_sessions()[0].title == head + "...");
}

TEST_CASE("Memory: buka, hapus, dan clear sesi") {
    Memory m(":memory:");
    m.add_turn("A", "a");
    const auto a = m.current_session();
    m.new_session();
    m.add_turn("B", "b");

    CHECK(m.list_sessions().size() == 2);
    CHECK_FALSE(m.open_session(999));
    CHECK_FALSE(m.delete_session(999));
    REQUIRE(m.open_session(a));
    CHECK(m.load_recent(10).front().content == "A");

    m.clear_messages();
    CHECK(m.current_session() == 0);
    CHECK(m.list_sessions().size() == 1);
}

TEST_CASE("Memory: channel terpisah, fakta bersama, data bertahan") {
    TempDir t;
    const std::string db = (t.path / "m.db").string();
    {
        Memory local(db);
        local.add_turn("halo", "hai");
        local.set_fact("nama", "lama");
        local.set_fact("nama", "hamm");
    }
    Memory tg(db, "telegram");
    CHECK(tg.list_sessions().empty());
    REQUIRE(tg.all_facts().size() == 1);
    CHECK(tg.all_facts()[0].second == "hamm");

    Memory local(db);
    CHECK(local.load_recent(10).size() == 2);  // lanjut sesi terakhir
    CHECK_FALSE(tg.open_session(local.current_session()));
}

TEST_CASE("Memory: database lama dimigrasi dan dicadangkan") {
    TempDir t;
    const std::string db = (t.path / "old.db").string();
    {
        SQLite::Database raw(db, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE);
        raw.exec("CREATE TABLE messages (id INTEGER PRIMARY KEY AUTOINCREMENT, role TEXT "
                 "NOT NULL, content TEXT NOT NULL, name TEXT NOT NULL DEFAULT '', "
                 "created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)");
        raw.exec("INSERT INTO messages (role, content) VALUES ('user', 'dulu')");
    }
    Memory m(db);
    REQUIRE(m.list_sessions().size() == 1);
    CHECK(m.list_sessions()[0].title == "Chat lama");
    CHECK(m.load_recent(10).size() == 1);

    int backups = 0;
    for (const auto& e : std::filesystem::directory_iterator(t.path)) {
        if (e.path().filename().string().rfind("old.db.bak-", 0) == 0) ++backups;
    }
    CHECK(backups == 1);
}