#pragma once

#include "memory/reminders.hpp"
#include "tools/path_guard.hpp"  // arg_string
#include "tools/tool.hpp"
#include "utils/string_utils.hpp"

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>

constexpr std::int64_t kReminderMaxMinutes = 525600;   // 365 hari
constexpr std::size_t kReminderMaxText = 300;
constexpr std::size_t kReminderListText = 80;
constexpr std::size_t kReminderListMax = 50;

// Potong di batas karakter UTF-8.
inline std::string reminder_clip(const std::string& s, std::size_t max) {
    if (s.size() <= max) return s;
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n) + "...";
}

// Karakter kontrol jadi spasi (teks ini ditampilkan di terminal), lalu dirapikan.
inline std::string reminder_clean(std::string s) {
    for (char& c : s) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (u < 0x20 || u == 0x7f) c = ' ';
    }
    return trim(s);
}

// "YYYY-MM-DD HH:MM" (boleh 'T') waktu lokal -> detik epoch, atau -1 bila tidak valid.
inline std::int64_t reminder_parse_local(const std::string& s) {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    char extra = 0;
    if (std::sscanf(s.c_str(), "%d-%d-%d%*[ T]%d:%d%c", &y, &mo, &d, &h, &mi, &extra) != 5) {
        return -1;
    }
    if (y < 2000 || y > 2100 || mo < 1 || mo > 12 || d < 1 || d > 31 ||
        h < 0 || h > 23 || mi < 0 || mi > 59) {
        return -1;
    }
    std::tm tm{};
    tm.tm_year = y - 1900;
    tm.tm_mon = mo - 1;
    tm.tm_mday = d;
    tm.tm_hour = h;
    tm.tm_min = mi;
    tm.tm_isdst = -1;
    const std::time_t t = std::mktime(&tm);
    if (t == static_cast<std::time_t>(-1)) return -1;
    // mktime menggeser tanggal yang tidak ada (mis. 30 Februari): tolak.
    if (tm.tm_year != y - 1900 || tm.tm_mon != mo - 1 || tm.tm_mday != d) return -1;
    return static_cast<std::int64_t>(t);
}

// Tentukan waktu jatuh tempo dari args. false = `err` berisi alasannya.
inline bool reminder_resolve_due(const nlohmann::json& args, std::int64_t& due,
                                 std::string& err) {
    const std::int64_t now = reminder_now();
    const bool has_min = args.contains("in_minutes") && !args.at("in_minutes").is_null();
    const bool has_at = args.contains("at") && !args.at("at").is_null();
    if (has_min == has_at) {
        err = "Isi tepat salah satu: in_minutes atau at.";
        return false;
    }
    std::int64_t t = 0;
    if (has_min) {
        const auto& v = args.at("in_minutes");
        if (!v.is_number_integer()) {
            err = "in_minutes harus bilangan bulat.";
            return false;
        }
        const std::int64_t m = v.get<std::int64_t>();
        if (m < 1 || m > kReminderMaxMinutes) {
            err = "in_minutes harus 1 sampai 525600.";
            return false;
        }
        t = now + m * 60;
    } else {
        t = reminder_parse_local(trim(arg_string(args, "at", "")));
        if (t < 0) {
            err = "Format at harus 'YYYY-MM-DD HH:MM' (waktu lokal) dengan tanggal yang valid.";
            return false;
        }
        if (t <= now) {
            err = "Waktu itu sudah lewat.";
            return false;
        }
        if (t > now + kReminderMaxMinutes * 60) {
            err = "Waktu terlalu jauh (maks 365 hari).";
            return false;
        }
    }
    due = t;
    return true;
}

class SetReminderTool : public Tool {
public:
    explicit SetReminderTool(Reminders& r, bool telegram_mode = false)
        : reminders_(r), telegram_(telegram_mode) {}

    std::string name() const override { return "set_reminder"; }

    std::string description() const override {
        std::string d =
            "Membuat pengingat. Saat waktunya tiba, Luna menampilkan teksnya di layar "
            "(tanpa memanggil model); hanya berbunyi selagi Luna terbuka. Isi TEPAT SALAH "
            "SATU: in_minutes (berapa menit lagi) atau at (waktu lokal 'YYYY-MM-DD HH:MM'). "
            "Waktu sekarang ada di system prompt.";
        if (telegram_) {
            d += " CATATAN: di mode Telegram pengingat TIDAK dikirim ke Telegram; "
                 "hanya tampil saat Luna dibuka di TUI atau CLI. Jangan menjanjikan notifikasi ke chat ini.";
        }
        return d;
    }

    nlohmann::json parameters() const override {
        return {{"type", "object"},
                {"properties",
                 {{"text", {{"type", "string"}, {"description", "Isi pengingat, singkat"}}},
                  {"in_minutes", {{"type", "integer"}, {"description", "Berapa menit lagi (1-525600)"}}},
                  {"at", {{"type", "string"},
                          {"description", "Waktu lokal, mis. '2026-12-11 15:00'"}}}}},
                {"required", {"text"}}};
    }

    Risk risk(const nlohmann::json&) const override { return Risk::Write; }

    std::string describe(const nlohmann::json& args) const override {
        try {
            const std::string text =
                reminder_clip(reminder_clean(arg_string(args, "text", "")), kReminderMaxText);
            std::int64_t due = 0;
            std::string err;
            if (!reminder_resolve_due(args, due, err)) {
                return "Membuat pengingat (tidak valid: " + err + ")";
            }
            return "Membuat pengingat \"" + text + "\" pada " + reminder_local(due, true) +
                   " (dalam " + reminder_in(due - reminder_now()) + ")";
        } catch (const std::exception& e) {
            return std::string("Membuat pengingat (tidak valid: ") + e.what() + ")";
        }
    }

    std::string execute(const nlohmann::json& args) override {
        const std::string text =
            reminder_clip(reminder_clean(arg_string(args, "text", "")), kReminderMaxText);
        if (text.empty()) return "Error: teks pengingat kosong.";
        std::int64_t due = 0;
        std::string err;
        if (!reminder_resolve_due(args, due, err)) return "Error: " + err;
        try {
            const std::int64_t id = reminders_.add(text, due);
            std::string msg = "Pengingat #" + std::to_string(id) + " tersimpan: " +
                              reminder_local(due, true) + " (dalam " +
                              reminder_in(due - reminder_now()) + ").";
            if (telegram_) {
                msg += " Akan tampil di layar Luna (TUI/CLI) saat jatuh tempo, "
                       "TIDAK dikirim ke Telegram.";
            }
            return msg;
        } catch (const std::exception& e) {
            return std::string("Error: ") + e.what();
        }
    }

private:
    Reminders& reminders_;
    bool telegram_;
};

class ListRemindersTool : public Tool {
public:
    explicit ListRemindersTool(Reminders& r) : reminders_(r) {}

    std::string name() const override { return "list_reminders"; }

    std::string description() const override {
        return "Menampilkan pengingat yang masih menunggu (id, waktu, teks). Id dipakai cancel_reminder.";
    }

    nlohmann::json parameters() const override {
        return {{"type", "object"}, {"properties", nlohmann::json::object()}};
    }

    Risk risk(const nlohmann::json&) const override { return Risk::Safe; }

    std::string describe(const nlohmann::json&) const override {
        return "Melihat daftar pengingat";
    }

    std::string execute(const nlohmann::json&) override {
        const auto all = reminders_.pending();
        if (all.empty()) return "Tidak ada pengingat yang menunggu.";
        std::string out;
        std::size_t shown = 0;
        for (const auto& r : all) {
            if (shown++ >= kReminderListMax) {
                out += "[dipotong, total " + std::to_string(all.size()) + " pengingat]\n";
                break;
            }
            out += "#" + std::to_string(r.id) + " · " + reminder_local(r.due, true) + " · " +
                   reminder_clip(r.text, kReminderListText) + "\n";
        }
        return out;
    }

private:
    Reminders& reminders_;
};

class CancelReminderTool : public Tool {
public:
    explicit CancelReminderTool(Reminders& r) : reminders_(r) {}

    std::string name() const override { return "cancel_reminder"; }

    std::string description() const override {
        return "Membatalkan satu pengingat yang masih menunggu berdasarkan id dari list_reminders.";
    }

    nlohmann::json parameters() const override {
        return {{"type", "object"},
                {"properties", {{"id", {{"type", "integer"}, {"description", "Id pengingat"}}}}},
                {"required", {"id"}}};
    }

    Risk risk(const nlohmann::json&) const override { return Risk::Write; }

    std::string describe(const nlohmann::json& args) const override {
        if (args.contains("id") && args.at("id").is_number_integer()) {
            return "Membatalkan pengingat #" + std::to_string(args.at("id").get<std::int64_t>());
        }
        return "Membatalkan pengingat (id tidak valid)";
    }

    std::string execute(const nlohmann::json& args) override {
        if (!args.contains("id") || !args.at("id").is_number_integer()) {
            return "Error: id harus bilangan bulat.";
        }
        const std::int64_t id = args.at("id").get<std::int64_t>();
        try {
            if (reminders_.cancel(id)) return "Pengingat #" + std::to_string(id) + " dibatalkan.";
        } catch (const std::exception& e) {
            return std::string("Error: ") + e.what();
        }
        return "Error: pengingat #" + std::to_string(id) + " tidak ada atau sudah berbunyi.";
    }

private:
    Reminders& reminders_;
};