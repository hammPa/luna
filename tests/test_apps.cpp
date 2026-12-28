#include "helpers.hpp"
#include "app/doctor/add_app.hpp"
#include "tools/builtin/system/close_app.hpp"
#include "tools/builtin/system/open_app.hpp"

#include <doctest.h>

using Apps = std::map<std::string, AppEntry>;

TEST_CASE("open_app: validasi 'run'") {
    TempDir t;
    const std::string spaced = (t.path / "Ada Spasi" / "app.exe").u8string();

    CHECK_NOTHROW(OpenAppTool(Apps{{"a", {"code", ""}}}));
    CHECK_NOTHROW(OpenAppTool(Apps{{"a", {spaced, ""}}}));
    CHECK_THROWS(OpenAppTool(Apps{{"a", {"", ""}}}));
    CHECK_THROWS(OpenAppTool(Apps{{"a", {"code --new", ""}}}));
}

TEST_CASE("open_app: nama di luar daftar ditolak") {
    OpenAppTool tool(Apps{{"a", {"code", ""}}});
    CHECK_THROWS(tool.execute({{"name", "lain"}}));
    CHECK_THROWS(tool.execute({{"name", 5}}));
    CHECK(tool.risk({}) == Risk::Execute);
}

TEST_CASE("close_app: hanya yang punya 'process'") {
    const CloseAppTool tool(Apps{{"steam", {"x", "steam"}}, {"files", {"y", ""}}});
    CHECK(tool.parameters()["properties"]["name"]["enum"] == nlohmann::json{"steam"});
    CHECK(tool.risk({}) == Risk::Destructive);

    CHECK(CloseAppTool(Apps{}).empty());
    CHECK_THROWS(CloseAppTool(Apps{{"a", {"x", "dua kata"}}}));
    CHECK_THROWS(CloseAppTool(Apps{{"a", {"x", "-9"}}}));
}

TEST_CASE("doctor: simpan dua kali, .bak tertimpa") {
    TempDir t;
    const auto cfg = t.path / "config.json";
    write_text(cfg, R"({"apps": {}})");

    doctor::save(cfg.string(), "satu", "a", "a");
    CHECK_NOTHROW(doctor::save(cfg.string(), "dua", "b", ""));

    const auto now = nlohmann::json::parse(read_text(cfg));
    const auto bak = nlohmann::json::parse(read_text(t.path / "config.json.bak"));
    CHECK(now["apps"].size() == 2);
    CHECK(bak["apps"].size() == 1);
}

#ifndef _WIN32
TEST_CASE("close_app Linux: kandidat nama proses") {
    using app_control::process_candidates;
    CHECK(process_candidates("mintdrivers") ==
          std::vector<std::string>{"mintdrivers", "mintdrivers.py", "mintdrivers.sh",
                                   "mintdrivers-bin"});
    // Dipotong di 15 karakter, tanpa duplikat.
    CHECK(process_candidates("nama-yang-sangat-panjang") ==
          std::vector<std::string>{"nama-yang-sanga"});
}
#endif