#include "helpers.hpp"
#include "auth/totp.hpp"
#include "llm/openai/openai_format.hpp"
#include "memory/reminders.hpp"
#include "platform/path_rules.hpp"
#include "telegram/telegram_format.hpp"
#include "tools/builtin/system/open_url.hpp"
#include "utils/ctx_format.hpp"
#include "utils/format_utils.hpp"
#include "utils/string_utils.hpp"

#include <doctest.h>

using nlohmann::json;

TEST_CASE("trim, human_size, ctx_format") {
    CHECK(trim("  a b \r\n") == "a b");
    CHECK(trim(" \t ").empty());
    CHECK(human_size(1023) == "1023 B");
    CHECK(human_size(1024) == "1.0 KB");
    CHECK(human_size(1024 * 1024) == "1.0 MB");
    CHECK(ctx_fmt::estimate_tokens(4) == 2);
    CHECK(ctx_fmt::compact(999) == "999");
    CHECK(ctx_fmt::compact(1500) == "1.5k");
    CHECK(ctx_fmt::percent(-1, 100) == -1);
    CHECK(ctx_fmt::percent(1, 0) == -1);
    CHECK(ctx_fmt::percent(100000, 1) == 999);
    CHECK(ctx_fmt::level(59) == 0);
    CHECK(ctx_fmt::level(85) == 1);
    CHECK(ctx_fmt::level(86) == 2);
}

TEST_CASE("TOTP: benar, dipakai ulang, salah, terkunci, error") {
    const TotpCodeFn gen = [](std::time_t t) { return std::to_string(100000 + t / 30); };
    const std::time_t now = 3000;  // langkah 100
    TotpVerifier v(gen, 3, 10);
    CHECK(v.verify("100100", now) == TotpResult::Ok);
    CHECK(v.verify("100100", now) == TotpResult::Reused);
    CHECK(v.verify("100101", now) == TotpResult::Ok);  // toleransi satu langkah
    CHECK(v.verify("100103", now) == TotpResult::Wrong);
    CHECK(v.verify("abc", now) == TotpResult::Wrong);
    CHECK(v.verify("", now) == TotpResult::Wrong);
    CHECK(v.verify("100102", now + 60) == TotpResult::Locked);

    TotpVerifier broken([](std::time_t) -> std::string { throw std::runtime_error("x"); });
    CHECK(broken.verify("123456", now) == TotpResult::Error);
}

TEST_CASE("pengingat: urut, sekali bunyi, batal, batas") {
    Reminders r(":memory:");
    const auto late = r.add("b", 200);
    r.add("a", 100);
    CHECK(r.pending().front().text == "a");
    CHECK(r.take_due(99).empty());
    CHECK(r.take_due(100).size() == 1);
    CHECK(r.take_due(100).empty());
    CHECK(r.cancel(late));
    CHECK_FALSE(r.cancel(late));
    for (std::size_t i = 0; i < Reminders::kMaxPending; ++i) r.add("x", 1);
    CHECK_THROWS(r.add("lebih", 1));

    CHECK(reminder_in(59) == "kurang dari semenit");
    CHECK(reminder_in(3600) == "1 jam");
    CHECK(reminder_in(90060) == "1 hari 1 jam 1 menit");
    CHECK(format_reminder({1, 100, "t"}, 190).find("terlewat") == std::string::npos);
    CHECK(format_reminder({1, 100, "t"}, 191).find("terlewat") != std::string::npos);
}

TEST_CASE("format OpenAI: pesan dan tool") {
    Message tool = make_msg("tool", "hasil");
    tool.tool_call_id = "1";
    tool.name = "n";
    const json t = openai::to_openai_message(tool);
    CHECK(t["tool_call_id"] == "1");
    CHECK_FALSE(t.contains("name"));

    Message a = make_msg("assistant", "");
    a.tool_calls = {{"1", "f", {{"x", "\xff"}}, nullptr}};  // byte bukan UTF-8
    const json j = openai::to_openai_message(a);
    CHECK(j["tool_calls"][0]["function"]["arguments"].is_string());
    CHECK_FALSE(j["tool_calls"][0].contains("extra_content"));

    CHECK(openai::extract_text(json::parse(R"([{"text":"a"},{"x":1},{"text":"b"}])")) == "ab");
    CHECK(openai::extract_text(nullptr).empty());
    CHECK(openai::to_openai_tools(json::array()).empty());
}

TEST_CASE("open_url: hanya http(s) tanpa spasi") {
    OpenUrlTool open;
    for (const std::string& url : {std::string(""), std::string("file:///etc/passwd"),
                                   std::string("javascript:alert(1)"), std::string("https://a b"),
                                   std::string("https://a\nb"),
                                   "https://" + std::string(2100, 'a')}) {
        CAPTURE(url);
        CHECK_THROWS(open.execute({{"url", url}}));  // ditolak sebelum browser dibuka
    }
}

TEST_CASE("format Telegram: HTML di-escape dan dipecah") {
    CHECK(tgfmt::esc("<a&b>") == "&lt;a&amp;b&gt;");
    CHECK_FALSE(tgfmt::safe_url("javascript:x"));
    CHECK(tgfmt::to_chunks("").at(0).html == "(kosong)");
    const auto chunks = tgfmt::to_chunks(std::string(9000, 'a'), 3500);
    CHECK(chunks.size() >= 3);
    for (const auto& c : chunks) CHECK(c.html.size() <= 3500);
}

#ifdef _WIN32
TEST_CASE("Windows: nama path berbahaya ditolak") {
    for (const std::string p : {"CON", "a/nul.txt", "com1", "\\\\server\\x", "//x/y", "ab:c",
                                "a.", "a ", "x?y"}) {
        CAPTURE(p);
        CHECK(pathrules::unsafe_reason(p).has_value());
    }
    for (const char* p : {"C:\\a\\b.txt", "console.txt", "..\\a", "a b/c"}) {
        CAPTURE(p);
        CHECK_FALSE(pathrules::unsafe_reason(p).has_value());
    }
}
#endif