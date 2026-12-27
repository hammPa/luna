#include "helpers.hpp"
#include "tools/builtin/files/append_file.hpp"
#include "tools/builtin/files/create_dir.hpp"
#include "tools/builtin/files/create_file.hpp"
#include "tools/builtin/files/delete_file.hpp"
#include "tools/builtin/files/grep_files.hpp"
#include "tools/builtin/files/list_dir.hpp"
#include "tools/builtin/files/move_file.hpp"
#include "tools/builtin/files/patch_file.hpp"
#include "tools/builtin/files/read_file.hpp"
#include "tools/builtin/files/search_files.hpp"
#include "tools/builtin/files/write_file.hpp"

#include <doctest.h>

namespace fs = std::filesystem;
using nlohmann::json;

namespace {
struct Ws {
    TempDir t;
    PathGuard guard{{t.path.string()}};
    fs::path at(const char* p) const { return t.path / p; }
};
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
}  // namespace

TEST_CASE("create dan write") {
    Ws w;
    CreateFileTool create(w.guard);
    WriteFileTool write(w.guard);
    CHECK(write.risk({{"path", "a.txt"}}) == Risk::Write);
    create.execute({{"path", "a.txt"}, {"content", "satu"}});
    CHECK_THROWS(create.execute({{"path", "a.txt"}, {"content", "dua"}}));
    CHECK(write.risk({{"path", "a.txt"}}) == Risk::Destructive);
    write.execute({{"path", "a.txt"}, {"content", "dua"}});
    CHECK(read_text(w.at("a.txt")) == "dua");
    CHECK_THROWS(write.execute({{"path", "../x"}, {"content", "y"}}));
    CHECK_THROWS(write.execute({{"path", "b"}, {"content", std::string(256 * 1024 + 1, 'x')}}));
    CHECK_FALSE(fs::exists(w.at("b")));
}

TEST_CASE("read_file") {
    Ws w;
    ReadFileTool read(w.guard);
    write_text(w.at("kosong"), "");
    write_text(w.at("biner"), std::string("a\0b", 3));
    write_text(w.at("besar"), std::string(70000, 'x'));
    write_text(w.at(".env"), "KUNCI=1");
    CHECK(read.execute({{"path", "kosong"}}) == "(file kosong)");
    CHECK(has(read.execute({{"path", "besar"}}), "[dipotong"));
    for (const char* p : {"biner", ".env", "tidakada", ".", ""}) {
        CAPTURE(p);
        CHECK_THROWS(read.execute({{"path", p}}));
    }
}

TEST_CASE("patch_file: harus tepat satu kecocokan") {
    Ws w;
    PatchFileTool patch(w.guard);
    write_text(w.at("a"), "x y x");
    CHECK_THROWS(patch.execute({{"path", "a"}, {"old", "x"}, {"new", "z"}}));
    CHECK_THROWS(patch.execute({{"path", "a"}, {"old", "q"}, {"new", "z"}}));
    CHECK_THROWS(patch.execute({{"path", "a"}, {"old", ""}, {"new", "z"}}));
    CHECK_THROWS(patch.execute({{"path", "tidakada"}, {"old", "x"}, {"new", "z"}}));
    CHECK(read_text(w.at("a")) == "x y x");
    patch.execute({{"path", "a"}, {"old", "y"}, {"new", "Y"}});
    CHECK(read_text(w.at("a")) == "x Y x");
}

TEST_CASE("append, create_dir, move") {
    Ws w;
    AppendFileTool append(w.guard);
    CreateDirTool mkdir(w.guard);
    MoveFileTool move(w.guard);
    CHECK(has(append.execute({{"path", "a"}, {"content", "x"}}), "Error"));
    write_text(w.at("a"), "1");
    append.execute({{"path", "a"}, {"content", "2"}});
    CHECK(read_text(w.at("a")) == "12");
    CHECK(has(append.execute({{"path", "a"}, {"content", std::string(256 * 1024, 'x')}}), "Error"));

    mkdir.execute({{"path", "d/e"}});
    CHECK(fs::is_directory(w.at("d/e")));
    CHECK(has(mkdir.execute({{"path", "d/e"}}), "sudah ada"));
    CHECK(has(mkdir.execute({{"path", "a"}}), "Error"));

    write_text(w.at("b"), "b");
    CHECK(has(move.execute({{"from", "a"}, {"to", "b"}}), "Error"));  // tidak menimpa
    CHECK(has(move.execute({{"from", "a"}, {"to", "a"}}), "Error"));
    CHECK(has(move.execute({{"from", "a"}, {"to", "x.key"}}), "Error"));
    CHECK(has(move.execute({{"from", "hantu"}, {"to", "c"}}), "Error"));
    move.execute({{"from", "a"}, {"to", "baru/c"}});
    CHECK(read_text(w.at("baru/c")) == "12");
}

TEST_CASE("delete_file memindah ke .trash") {
    Ws w;
    DeleteFileTool del(w.guard);
    write_text(w.at("a"), "1");
    write_text(w.at("memory.db"), "x");
    fs::create_directory(w.at("folder"));
    del.execute({{"path", "a"}});
    CHECK_FALSE(fs::exists(w.at("a")));
    std::string moved;
    for (const auto& e : fs::directory_iterator(w.at(".trash"))) moved = e.path().filename().string();
    REQUIRE(!moved.empty());
    CHECK_THROWS(del.execute({{"path", ".trash/" + moved}}));
    for (const char* p : {".", ".trash", "folder", "memory.db", "tidakada"}) {
        CAPTURE(p);
        CHECK_THROWS(del.execute({{"path", p}}));
    }
}

TEST_CASE("list, search, grep menyembunyikan yang rahasia") {
    Ws w;
    ListDirTool list(w.guard);
    SearchFilesTool search(w.guard);
    GrepFilesTool grep(w.guard);
    CHECK(list.execute(json::object()) == "(folder kosong)");
    fs::create_directories(w.at("sub"));
    fs::create_directories(w.at(".git"));
    write_text(w.at("sub/Laporan.txt"), "nol\r\nPAJAK dibayar\n");
    write_text(w.at(".git/laporan"), "pajak");
    write_text(w.at("laporan.key"), "pajak");

    CHECK(has(list.execute({{"path", "sub"}}), "Laporan.txt"));
    CHECK_THROWS(list.execute({{"path", "sub/Laporan.txt"}}));

    const auto found = search.execute({{"pattern", "laporan"}});
    CHECK(has(found, "Laporan.txt"));
    CHECK_FALSE(has(found, ".git"));
    CHECK_FALSE(has(found, ".key"));
    CHECK_THROWS(search.execute({{"pattern", ""}}));

    const auto lines = grep.execute({{"pattern", "pajak"}});
    CHECK(has(lines, "Laporan.txt:2: PAJAK dibayar"));
    CHECK_FALSE(has(lines, ".git"));
    CHECK_FALSE(has(lines, ".key"));
    CHECK(grep.execute({{"pattern", "zzz"}}) == "Tidak ada yang cocok.");
    CHECK_THROWS(grep.execute({{"pattern", "pajak"}, {"path", "laporan.key"}}));
    CHECK_THROWS(grep.execute({{"pattern", std::string(201, 'a')}}));
}