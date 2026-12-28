#include "llm/openai/openai_format.hpp"

#include <doctest.h>

using nlohmann::json;

static std::vector<Toolcall> parse(const char* text) {
    return openai::parse_tool_calls(json::parse(text));
}

TEST_CASE("parse_tool_calls: tidak ada tool call") {
    CHECK(parse(R"({})").empty());
    CHECK(parse(R"({"tool_calls": null})").empty());
    CHECK(parse(R"({"tool_calls": "x"})").empty());
    CHECK(parse(R"({"tool_calls": [1, {}, {"function": "x"}]})").empty());
}

TEST_CASE("parse_tool_calls: argumen string maupun objek") {
    const auto r = parse(R"({"tool_calls": [
        {"id": "1", "function": {"name": "a", "arguments": "{\"x\":1}"}},
        {"id": "2", "function": {"name": "b", "arguments": {"y": 2}}}]})");
    REQUIRE(r.size() == 2);
    CHECK(r[0].arguments["x"] == 1);
    CHECK(r[1].arguments["y"] == 2);
}

TEST_CASE("parse_tool_calls: JSON ngawur tidak membuat error") {
    const auto r = parse(R"({"tool_calls": [
        {"id": null, "function": {"name": "a", "arguments": "{rusak"}},
        {"id": 7, "function": {"name": "b", "arguments": "[1]"}},
        {"id": "3", "function": {"name": null}},
        {"id": "4", "function": {"name": 5}}]})");
    REQUIRE(r.size() == 2);
    CHECK(r[0].id.empty());
    CHECK(r[0].arguments == json::object());
    CHECK(r[1].id.empty());
    CHECK(r[1].arguments == json::object());
}

TEST_CASE("parse_tool_calls: extra_content disimpan") {
    const auto r = parse(R"({"tool_calls": [
        {"function": {"name": "a"}, "extra_content": {"k": "v"}}]})");
    REQUIRE(r.size() == 1);
    CHECK(r[0].extra["k"] == "v");
}