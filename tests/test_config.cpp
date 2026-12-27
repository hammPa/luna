#include "helpers.hpp"
#include "utils/config.hpp"

#include <nlohmann/json.hpp>

#include <doctest.h>

using nlohmann::json;

namespace {

json base() {
    return json::parse(R"({
      "active": {"provider": "p", "model": "m"},
      "providers": {"p": {"backend": "openai", "base_url": "http://x/v1", "api_key_env": "K",
        "timeout_sec": 5, "models": {"m": {"max_context": 4096, "history_limit": 20}}}},
      "memory_db": ":memory:", "log_file": "off"})");
}

Config load(const json& j) {
    TempDir t;
    write_text(t.path / "c.json", j.dump());
    return load_config((t.path / "c.json").string());
}

}  // namespace

TEST_CASE("config: minimal yang sah") {
    const Config c = load(base());
    CHECK(c.model == "m");
    CHECK(c.base_url == "http://x/v1");
    CHECK(c.history_limit == 20);
    CHECK(c.memory_db == ":memory:");
    CHECK(c.log_file.empty());
}

TEST_CASE("config: path relatif dihitung dari folder config") {
    TempDir t;
    json j = base();
    j["allowed_dirs"] = {"ws"};
    write_text(t.path / "c.json", j.dump());
    const Config c = load_config((t.path / "c.json").string());
    CHECK(std::filesystem::path(c.allowed_dirs.at(0)) == t.path / "ws");
}

TEST_CASE("config: apps format lama dan baru") {
    json j = base();
    j["apps"] = {{"a", "code"}, {"b", {{"run", "x"}, {"process", "y"}}}};
    const Config c = load(j);
    CHECK(c.apps.at("a").run == "code");
    CHECK(c.apps.at("a").process.empty());
    CHECK(c.apps.at("b").process == "y");
}

TEST_CASE("config: isi salah ditolak") {
    const std::pair<const char*, const char*> bad[] = {
        {"/model", R"("m")"},
        {"/active/model", R"("lain")"},
        {"/active/provider", R"("lain")"},
        {"/providers", R"({})"},
        {"/providers/p/models/m/history_limit", "0"},
        {"/providers/p/timeout_sec", R"("lima")"},
        {"/max_send_mb", "0"},
        {"/max_send_mb", "51"},
        {"/log_level", R"("ribut")"},
        {"/log_max_kb", "1"},
        {"/input_history_max", "-1"},
        {"/profiles", "[]"},
        {"/active_profile", R"("hantu")"},
        {"/search", R"({"max_results": 11})"},
        {"/allowed_dirs", R"("bukan-array")"}};
    for (const auto& [path, value] : bad) {
        CAPTURE(path);
        CAPTURE(value);
        json j = base();
        j[json::json_pointer(path)] = json::parse(value);
        CHECK_THROWS_AS(load(j), std::runtime_error);
    }
}

TEST_CASE("config: file hilang atau bukan JSON") {
    TempDir t;
    CHECK_THROWS(load_config((t.path / "tidakada").string()));
    write_text(t.path / "c.json", "{rusak");
    CHECK_THROWS(load_config((t.path / "c.json").string()));
}