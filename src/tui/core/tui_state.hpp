#pragma once

#include "tui/render/tui_render.hpp"
#include "tui/render/tui_text.hpp"
#include "memory/memory.hpp"
#include "utils/config.hpp"

#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include <utility>

// Seluruh state TUI di satu tempat.
struct TuiState {
    // Dibagi dengan thread kerja.
    std::mutex mu;                 // melindungi lines
    std::vector<Line> lines;
    std::atomic<bool> busy{false};
    std::atomic<bool> quit{false};
    std::atomic<int> frame{0};
    std::atomic<bool> cancelling{false};   // Esc sudah ditekan untuk giliran ini
    std::mutex notice_mu;          // melindungi notice (mutex sendiri agar tidak bentrok dengan mu)
    std::string notice;            // mis. "kena rate limit, coba ulang 1/2 dalam 14 dtk..."

    bool picker_open = false;                 // daftar sesi
    bool picker_confirm = false;              // Ctrl+D pertama sudah ditekan
    int picker_sel = 0;
    std::vector<SessionInfo> sessions;


    bool model_open = false;                  // daftar model
    int model_sel = 0;
    int model_active = 0;
    std::vector<ModelChoice> model_choices;
    

    bool profile_open = false;                // daftar profil
    int profile_sel = 0;
    int profile_active = -1;
    std::vector<std::pair<std::string, std::string>> profile_choices;  // nama, keterangan


    bool tool_open = false;                   // daftar tool
    int tool_sel = 0;
    std::vector<std::pair<std::string, bool>> tool_choices;  // nama, aktif

    // Hanya disentuh thread UI (event dan render): tanpa mutex.
    std::string input;
    int cursor = 0;                // posisi kursor kotak input
    int scroll = 0;                // baris dari bawah; 0 = ikuti pesan terbaru
    int last_total = 0;            // jumlah baris isi pada render sebelumnya
    int menu_sel = 0;
    std::string menu_input;        // untuk mereset pilihan saat input berubah

    std::vector<std::string> input_history;   // pesan yang pernah dikirim (lama -> baru)
    int hist_pos = -1;                        // -1 = tidak sedang menelusuri
    std::string draft;                        // ketikan sebelum menelusuri
    std::size_t history_max = 100;

    void add(const std::string& role, const std::string& msg) {
        std::lock_guard<std::mutex> lk(mu);
        lines.push_back({role, tui_text::sanitize(msg)});
    }

    void set_notice(const std::string& s) {
        std::lock_guard<std::mutex> lk(notice_mu);
        notice = tui_text::sanitize(s);
    }

    std::string get_notice() {
        std::lock_guard<std::mutex> lk(notice_mu);
        return notice;
    }
};