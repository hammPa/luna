#include "app/chat_session.hpp"
#include "utils/cancel.hpp"

#include <doctest.h>

#include <deque>

using nlohmann::json;

namespace {

// Model tiruan: membalas sesuai antrean dan mencatat apa yang dikirim.
struct FakeBackend : LLMBackend {
    std::deque<std::function<LLMResponse()>> script;
    std::vector<std::vector<Message>> seen;
    std::vector<std::size_t> tool_counts;

    LLMResponse chat(const std::vector<Message>& h, const json& tools) override {
        seen.push_back(h);
        tool_counts.push_back(tools.size());
        if (script.empty()) return {"habis", {}, -1};
        auto next = script.front();
        script.pop_front();
        return next();
    }
    std::string name() const override { return "fake"; }

    void say(const std::string& text) {
        script.push_back([text] { return LLMResponse{text, {}, -1}; });
    }
    void call(const std::string& id, json args = json::object()) {
        script.push_back([id, args] {
            return LLMResponse{"", {Toolcall{id, "echo", args, {{"k", 1}}}}, -1};
        });
    }
};

struct CountTool : Tool {
    int& runs;
    explicit CountTool(int& r) : runs(r) {}
    std::string name() const override { return "echo"; }
    std::string description() const override { return "tes"; }
    json parameters() const override { return {{"type", "object"}}; }
    Risk risk(const json&) const override { return Risk::Safe; }
    std::string describe(const json&) const override { return "echo"; }
    std::string execute(const json&) override { ++runs; return "ok\nbaris dua"; }
};

struct Rig {
    Config cfg;
    FakeBackend llm;
    Memory memory{":memory:"};
    DenyPrompter prompter;
    PermissionGate gate{PermissionPolicy{}, prompter};
    ToolRegistry tools{gate};
    int runs = 0;
    ChatSession session{cfg, llm, memory, tools};
    Rig() { tools.add(std::make_unique<CountTool>(runs)); }
};

}  // namespace

TEST_CASE("send: balasan disimpan, fakta masuk system prompt") {
    Rig r;
    r.memory.set_fact("nama", "hamm");
    r.llm.say("hai");
    CHECK(r.session.send("halo") == "hai");
    CHECK(r.session.history_size() == 2);
    CHECK(r.memory.load_recent(10).size() == 2);
    CHECK(r.llm.seen[0][0].role == "system");
    CHECK(r.llm.seen[0][0].content.find("nama: hamm") != std::string::npos);
    CHECK(r.session.ctx_estimated());
    CHECK(r.session.ctx_used() > 0);
}

TEST_CASE("send: usage dari provider dipakai") {
    Rig r;
    r.llm.script.push_back([] { return LLMResponse{"a", {}, 123}; });
    r.session.send("x");
    CHECK(r.session.ctx_used() == 123);
    CHECK_FALSE(r.session.ctx_estimated());
}

TEST_CASE("send: error dan batal dikembalikan seperti semula") {
    Rig r;
    r.llm.script.push_back([]() -> LLMResponse { throw std::runtime_error("putus"); });
    CHECK_THROWS_AS(r.session.send("a"), std::runtime_error);
    r.llm.script.push_back([&r]() -> LLMResponse {
        r.session.cancel();
        return {"telat", {}, -1};
    });
    CHECK_THROWS_AS(r.session.send("b"), CancelledError);
    CHECK(r.session.history_size() == 0);
    CHECK(r.memory.list_sessions().empty());
}

TEST_CASE("send: tool jalan, panggilan identik tidak diulang") {
    Rig r;
    std::vector<ToolEvent> events;
    r.session.set_tool_event([&](const ToolEvent& e) { events.push_back(e); });
    r.llm.call("1");
    r.llm.call("2");
    r.llm.say("selesai");
    CHECK(r.session.send("x") == "selesai");
    CHECK(r.runs == 1);
    REQUIRE(events.size() == 1);
    CHECK(events[0].status == "ok");
    CHECK(r.llm.seen.back().back().tool_call_id == "2");
}

TEST_CASE("send: maksimal 5 putaran, putaran terakhir tanpa tool") {
    Rig r;
    for (int i = 0; i < 10; ++i) r.llm.call("id", {{"n", i}});
    const std::string reply = r.session.send("x");
    CHECK(r.llm.seen.size() == 5);
    CHECK(r.llm.tool_counts.back() == 0);
    CHECK(r.runs == 4);
    CHECK(reply.find("Sudah dijalankan") != std::string::npos);
    CHECK(reply.find("baris dua") == std::string::npos);
}

TEST_CASE("send: jawaban kosong diulang sekali, lalu tidak disimpan") {
    Rig r;
    r.llm.say("  \n");
    r.llm.say("");
    CHECK(r.session.send("x").find("tidak memberi jawaban") != std::string::npos);
    CHECK(r.llm.seen.size() == 2);
    CHECK(r.session.history_size() == 0);
    CHECK(r.memory.list_sessions().empty());
}

TEST_CASE("history_limit dan sesi") {
    Rig r;
    r.cfg.history_limit = 3;
    r.session.send("satu");
    r.session.send("dua");
    r.session.send("tiga");
    const auto& sent = r.llm.seen.back();
    CHECK(sent[1].role == "user");  // tidak diawali assistant
    CHECK(sent.size() <= 5);

    const auto id = r.memory.current_session();
    r.session.new_session();
    CHECK(r.session.history_size() == 0);
    CHECK(r.session.ctx_used() == -1);
    CHECK(r.session.open_session(id));
    CHECK_FALSE(r.session.open_session(999));
    CHECK(r.session.delete_session(id));
    CHECK(r.session.history_size() == 0);
}

TEST_CASE("set_backend membuang data milik provider lama") {
    Rig r;
    r.llm.call("1");
    r.llm.say("ok");
    r.session.send("x");
    FakeBackend other;
    r.session.set_backend(other);
    r.session.send("y");
    for (const auto& m : other.seen[0]) {
        for (const auto& c : m.tool_calls) CHECK(c.extra.is_null());
    }
}