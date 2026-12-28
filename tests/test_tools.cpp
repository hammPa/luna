#include "tools/builtin/system/calculator.hpp"
#include "tools/tool_registry.hpp"

#include <doctest.h>

using nlohmann::json;

namespace {

struct FakeTool : Tool {
    std::string id;
    Risk level;
    bool boom;
    FakeTool(std::string n, Risk r, bool b = false) : id(std::move(n)), level(r), boom(b) {}
    std::string name() const override { return id; }
    std::string description() const override { return "d"; }
    json parameters() const override { return json::object(); }
    Risk risk(const json&) const override { return level; }
    std::string describe(const json&) const override { return "aksi"; }
    std::string execute(const json&) override {
        if (boom) throw std::runtime_error("meledak");
        return "jalan";
    }
};

struct FakePrompter : Prompter {
    Decision answer = Decision::Deny;
    int asked = 0;
    bool offered_always = false;
    Decision ask(const std::string&, bool can_always, Risk) override {
        ++asked;
        offered_always = can_always;
        return answer;
    }
};

}  // namespace

TEST_CASE("izin: Safe lolos, Deny menolak tanpa bertanya") {
    FakePrompter p;
    PermissionGate gate(make_policy({{"write", "deny"}}), p);
    CHECK(gate.check(FakeTool("a", Risk::Safe), {}).allowed);
    CHECK_FALSE(gate.check(FakeTool("b", Risk::Write), {}).allowed);
    CHECK(p.asked == 0);
}

TEST_CASE("izin: tingkat berbahaya tidak pernah otomatis") {
    FakePrompter p;
    PermissionGate gate(make_policy({{"destructive", "allow"}, {"execute", "allow"},
                                     {"privileged", "allow"}, {"exfiltrate", "allow"}}), p);
    p.answer = Decision::AllowAlways;
    for (Risk r : {Risk::Destructive, Risk::Execute, Risk::Privileged, Risk::Exfiltrate}) {
        CHECK(gate.check(FakeTool("x", r), {}).allowed);
        CHECK(gate.check(FakeTool("x", r), {}).allowed);
        CHECK_FALSE(p.offered_always);
    }
    CHECK(p.asked == 8);
}

TEST_CASE("izin: always hanya untuk Write, per tool") {
    FakePrompter p;
    p.answer = Decision::AllowAlways;
    PermissionGate gate(PermissionPolicy{}, p);
    gate.check(FakeTool("a", Risk::Write), {});
    gate.check(FakeTool("a", Risk::Write), {});
    CHECK(p.asked == 1);
    gate.check(FakeTool("b", Risk::Write), {});
    CHECK(p.asked == 2);
}

TEST_CASE("make_policy: nilai tidak dikenal ditolak") {
    CHECK_THROWS(make_policy({{"tulis", "ask"}}));
    CHECK_THROWS(make_policy({{"write", "ya"}}));
}

TEST_CASE("registry: tidak pernah melempar saat run") {
    FakePrompter p;
    PermissionGate gate(PermissionPolicy{}, p);
    ToolRegistry reg(gate);
    CHECK(reg.empty());
    reg.add(std::make_unique<FakeTool>("a", Risk::Safe));
    reg.add(std::make_unique<FakeTool>("boom", Risk::Safe, true));
    reg.add(std::make_unique<FakeTool>("w", Risk::Write));
    CHECK_THROWS(reg.add(std::make_unique<FakeTool>("a", Risk::Safe)));
    CHECK_THROWS(reg.add(nullptr));

    CHECK(reg.run("a", {}) == "jalan");
    CHECK(reg.run("tidakada", {}).rfind("Error", 0) == 0);
    CHECK(reg.run("boom", {}).find("meledak") != std::string::npos);
    CHECK(reg.run("w", {}).rfind("User menolak", 0) == 0);

    CHECK(reg.set_enabled("a", false));
    CHECK_FALSE(reg.set_enabled("zzz", false));
    CHECK(reg.run("a", {}).rfind("Error", 0) == 0);
    CHECK(reg.schema().size() == 2);
}

TEST_CASE("registry: profil") {
    FakePrompter p;
    PermissionGate gate(PermissionPolicy{}, p);
    ToolRegistry reg(gate);
    reg.add(std::make_unique<FakeTool>("a", Risk::Safe));
    reg.add(std::make_unique<FakeTool>("b", Risk::Safe));
    reg.set_profiles({{"satu", {"a", "hantu"}}, {"semua", {"*"}}});

    std::vector<std::string> unknown;
    CHECK(reg.use_profile("satu", unknown));
    CHECK(unknown == std::vector<std::string>{"hantu"});
    CHECK(reg.schema().size() == 1);
    CHECK(reg.use_profile("semua", unknown));
    CHECK(reg.schema().size() == 2);
    CHECK_FALSE(reg.use_profile("x", unknown));
    CHECK(reg.active_profile() == "semua");
}

TEST_CASE("calculator: hitungan benar") {
    CalculatorTool c;
    const std::pair<const char*, const char*> cases[] = {
        {"1+2*3", "7"}, {"(1+2)*3", "9"}, {"2^3^2", "512"}, {"-2^2", "-4"}, {"10%3", "1"},
        {"sqrt(16)", "4"}, {"min(3,1,2)", "1"}, {"max(3,1,2)", "3"}, {"log(1000)", "3"},
        {"abs(-5)", "5"}, {"round(2.5)", "3"}, {"ln(e)", "1"}};
    for (const auto& [expr, want] : cases) {
        CAPTURE(expr);
        CHECK(c.execute({{"expression", expr}}) == want);
    }
}

TEST_CASE("calculator: masukan ngawur jadi pesan Error") {
    CalculatorTool c;
    for (const std::string& bad : {std::string(""), std::string("1/0"), std::string("5%0"),
                                   std::string("sqrt(-1)"), std::string("log(0)"),
                                   std::string("2+"), std::string("(2"), std::string("foo(1)"),
                                   std::string("1;2"), std::string("."), std::string("9^9999"),
                                   std::string(201, '1'),
                                   std::string(80, '(') + "1" + std::string(80, ')')}) {
        CAPTURE(bad);
        CHECK(c.execute({{"expression", bad}}).rfind("Error", 0) == 0);
    }
    CHECK(c.execute({{"expression", 5}}).rfind("Error", 0) == 0);
}