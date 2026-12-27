#include "helpers.hpp"
#include "tools/file_blocklist.hpp"
#include "tools/path_guard.hpp"

#include <doctest.h>

#include <stdexcept>

namespace fs = std::filesystem;

TEST_CASE("PathGuard: daftar folder tidak valid ditolak") {
    CHECK_THROWS_AS(PathGuard({}), std::runtime_error);
    CHECK_THROWS_AS(PathGuard({""}), std::runtime_error);
}

TEST_CASE("PathGuard: di dalam workspace boleh, di luar ditolak") {
    TempDir t;
    const fs::path ws = t.path / "ws";
    const PathGuard guard({ws.string()});

    CHECK(fs::is_directory(ws));  // dibuat otomatis
    CHECK(guard.resolve("a.txt") == ws / "a.txt");
    CHECK(guard.resolve(".") == ws);
    CHECK(guard.resolve("sub/../a.txt") == ws / "a.txt");

    CHECK_THROWS(guard.resolve(""));
    CHECK_THROWS(guard.resolve(std::string("a\0b", 3)));
    CHECK_THROWS(guard.resolve("../luar.txt"));
    CHECK_THROWS(guard.resolve((t.path / "luar.txt").string()));
    CHECK_THROWS(guard.resolve((t.path / "ws-evil" / "a").string()));  // awalan sama
}

#ifndef _WIN32  // membuat symlink di Windows butuh hak khusus
TEST_CASE("PathGuard: symlink ke luar workspace ditolak") {
    TempDir t;
    const PathGuard guard({(t.path / "ws").string()});
    fs::create_directory_symlink(t.path, t.path / "ws" / "keluar");
    CHECK_THROWS(guard.resolve("keluar/rahasia.txt"));
}
#endif

TEST_CASE("blocked_reason: file rahasia ditolak") {
    for (const char* p : {".env", ".env.local", "config.json", "CONFIG.JSON", "a.key",
                          "server.PEM", "memory.db", "memory.db-wal", "id_rsa.pub",
                          ".ssh/catatan.txt", "x/.git/HEAD"}) {
        CAPTURE(p);
        CHECK(blocked_reason(p).has_value());
    }
}

TEST_CASE("blocked_reason: file biasa boleh") {
    for (const char* p : {"catatan.txt", "env.txt", "my-config.json", "kunci.keynote",
                          "src/github/a.cpp", "data.dbx"}) {
        CAPTURE(p);
        CHECK_FALSE(blocked_reason(p).has_value());
    }
}