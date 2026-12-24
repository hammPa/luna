#pragma once

#include "tools/tool.hpp"
#include "platform/sysinfo.hpp"

#include <algorithm>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

// Data diambil lewat platform/sysinfo.hpp (tanpa program luar). Di sini hanya
// validasi argumen dan format teks. Tidak melaporkan hostname atau identitas,
// karena hasil tool dikirim ke provider LLM.
class SystemInfoTool : public Tool {
public:
    std::string name() const override { return "system_info"; }

    std::string description() const override {
        return "Info komputer: memori, beban CPU, disk (/), baterai, uptime.";
    }

    nlohmann::json parameters() const override {
        return {
            {"type", "object"},
            {"properties", {
                {"section", {{"type", "string"},
                             {"enum", {"all", "memory", "cpu", "disk", "battery", "uptime"}},
                             {"description", "Bagian yang diminta. Bawaan: all."}}}
            }},
            {"required", nlohmann::json::array()}
        };
    }

    Risk risk(const nlohmann::json&) const override { return Risk::Safe; }

    std::string describe(const nlohmann::json& args) const override {
        return "Membaca info sistem: " + section_from(args);
    }

    std::string execute(const nlohmann::json& args) override {
        const std::string sec = section_from(args);
        static const std::vector<std::string> ok = {"all", "memory", "cpu", "disk",
                                                    "battery", "uptime"};
        if (std::find(ok.begin(), ok.end(), sec) == ok.end()) {
            return "Error: section tidak dikenal. Pilihan: all, memory, cpu, disk, battery, uptime.";
        }
        const bool all = (sec == "all");
        std::string out;
        auto add = [&](const std::string& line) {
            if (!out.empty()) out += "\n";
            out += line;
        };
        if (all || sec == "memory")  add(memory_line());
        if (all || sec == "cpu")     add(cpu_line());
        if (all || sec == "disk")    add(disk_line());
        if (all || sec == "battery") add(battery_line());
        if (all || sec == "uptime")  add(uptime_line());
        return out;
    }

private:
    static std::string section_from(const nlohmann::json& args) {
        if (args.is_object()) {
            auto it = args.find("section");
            if (it != args.end() && it->is_string() && !it->get<std::string>().empty())
                return it->get<std::string>();
        }
        return "all";
    }

    static std::string gb(double bytes) {
        char b[32];
        std::snprintf(b, sizeof b, "%.1f GB", bytes / (1024.0 * 1024.0 * 1024.0));
        return b;
    }

    static std::string memory_line() {
        const sysinfo::Memory m = sysinfo::read_memory();
        if (m.total <= 0) return "Memori: tidak terbaca";
        const double used = m.total - m.avail;
        char pct[16];
        std::snprintf(pct, sizeof pct, "%.0f%%", used * 100.0 / m.total);
        std::string s = "Memori: terpakai " + gb(used) + " dari " + gb(m.total) + " (" + pct +
                        "), tersedia " + gb(m.avail);
        if (m.swap_total > 0) {
            s += "; swap terpakai " + gb(m.swap_total - m.swap_free) + " dari " + gb(m.swap_total);
        }
        return s;
    }

    static std::string cpu_line() {
        const sysinfo::Load l = sysinfo::read_load();
        if (!l.ok) return "CPU: beban tidak terbaca";
        char buf[96];
        std::snprintf(buf, sizeof buf, "CPU: %u core, beban rata-rata 1/5/15 menit: %.2f %.2f %.2f",
                      std::thread::hardware_concurrency(), l.m1, l.m5, l.m15);
        return buf;
    }

    static std::string disk_line() {
        const sysinfo::Disk d = sysinfo::read_disk();
        if (d.total <= 0) return "Disk (/): tidak terbaca";
        char pct[16];
        std::snprintf(pct, sizeof pct, "%.0f%%", (d.total - d.avail) * 100.0 / d.total);
        return "Disk (/): terpakai " + gb(d.total - d.avail) + " dari " + gb(d.total) + " (" + pct +
               "), tersisa " + gb(d.avail);
    }

    static std::string battery_line() {
        std::string out;
        for (const auto& b : sysinfo::read_batteries()) {
            if (!out.empty()) out += "; ";
            out += (b.capacity.empty() ? "?" : b.capacity) + "%" +
                   (b.status.empty() ? "" : " (" + b.status + ")");
        }
        return out.empty() ? "Baterai: tidak ada" : "Baterai: " + out;
    }

    static std::string uptime_line() {
        const sysinfo::Uptime u = sysinfo::read_uptime();
        if (!u.ok) return "Uptime: tidak terbaca";
        const long total = static_cast<long>(u.secs);
        const long d = total / 86400, h = (total % 86400) / 3600, m = (total % 3600) / 60;
        std::string s = "Uptime:";
        if (d > 0) s += " " + std::to_string(d) + " hari";
        if (h > 0 || d > 0) s += " " + std::to_string(h) + " jam";
        s += " " + std::to_string(m) + " menit";
        return s;
    }
};