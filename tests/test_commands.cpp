#include "app/commands.hpp"
#include "app/model_switcher.hpp"

#include <doctest.h>

#include <sstream>

namespace {

struct Echo : LLMBackend {
    LLMResponse chat(const std::vector<Message>&, const nlohmann::json&) override {
        return {"ok", {}, -1};
    }
    std::string name() const override { return "echo"; }
};

struct Models : ModelSwitcher {
    std::vector<ModelChoice> list{{"p", "a"}, {"p", "b"}};
    std::size_t now = 0;
    std::string error;
    const std::vector<ModelChoice>& choices() const override { return list; }
    std::size_t active() const override { return now; }
    std::string label() const override { return "x"; }
    std::string switch_to(std::size_t i) override {
        if (error.empty()) now = i;
        return error;
    }
};

struct Rig {
    Config cfg;
    Echo llm;
    Memory memory{":memory:"};
    DenyPrompter prompter;
    PermissionGate gate{PermissionPolicy{}, prompter};
    ToolRegistry tools{gate};
    Models models;
    ChatSession session{cfg, llm, memory, tools};

    std::string run(const std::string& line, const ConfirmFn& confirm = {}) {
        std::ostringstream out;
        CHECK(handle_command(line, memory, session, out, &tools, &models, confirm));
        return out.str();
    }
    bool has(const std::string& line, const std::string& part) {
        return run(line).find(part) != std::string::npos;
    }
};

}  // namespace

TEST_CASE("pesan biasa bukan perintah") {
    Rig r;
    std::ostringstream out;
    for (const char* line : {"halo", "/tidakada", "/newx", "/remember"}) {
        CAPTURE(line);
        CHECK_FALSE(handle_command(line, r.memory, r.session, out));
    }
    CHECK_FALSE(handle_command("/model", r.memory, r.session, out));  // tanpa models
}

TEST_CASE("/remember, /facts, /ctx, /help") {
    Rig r;
    CHECK(r.has("/facts", "belum ada"));
    CHECK(r.has("/remember tanpa", "Format"));
    CHECK(r.has("/remember =x", "tidak boleh kosong"));
    r.run("/remember  nama = hamm ");
    CHECK(r.has("/facts", "- nama: hamm"));
    CHECK(r.has("/ctx", "belum ada"));
    r.session.send("x");
    CHECK(r.has("/ctx", "ctx ~"));
    CHECK(r.has("/help", "/session"));
}

TEST_CASE("/session dan /clear") {
    Rig r;
    CHECK(r.has("/session", "belum ada"));
    r.session.send("topik");
    const std::string id = std::to_string(r.memory.current_session());
    CHECK(r.has("/session", "topik"));
    r.run("/new");
    CHECK(r.has("/session " + id, "2 pesan"));
    CHECK(r.has("/session 999", "tidak ada"));
    CHECK(r.has("/session abc", "Format"));
    CHECK(r.has("/session 99999999999999999999", "Format"));
    CHECK(r.has("/session delete " + id, "tidak tersedia"));
    r.run("/session delete " + id, [](const std::string&) { return false; });
    CHECK(r.memory.list_sessions().size() == 1);
    r.run("/session delete " + id, [](const std::string&) { return true; });
    CHECK(r.memory.list_sessions().empty());
    r.session.send("lagi");
    r.run("/clear");
    CHECK(r.memory.list_sessions().empty());
}

TEST_CASE("/model") {
    Rig r;
    CHECK(r.has("/model", "2. p"));
    CHECK(r.has("/model x", "Format"));
    CHECK(r.has("/model 0", "tidak ada"));
    CHECK(r.has("/model 3", "tidak ada"));
    CHECK(r.has("/model 1", "Sudah memakai"));
    r.models.error = "gagal";
    CHECK(r.has("/model 2", "Gagal ganti"));
    r.models.error.clear();
    CHECK(r.has("/model 2", "Model aktif"));
    CHECK(r.models.now == 1);
}

TEST_CASE("/tool dan /profile") {
    Rig r;
    CHECK(r.has("/tools", "0 dari 0"));
    CHECK(r.has("/tool", "Format"));
    CHECK(r.has("/tool on a b", "Format"));
    CHECK(r.has("/tool off hantu", "tidak ada"));
    CHECK(r.has("/profile", "Tidak ada profil"));
    CHECK(r.has("/profile x", "Profil tidak ada"));
}