#include "tui/core/session_picker.hpp"

#include "app/chat_session.hpp"
#include "tui/render/theme.hpp"

#include <algorithm>
#include <exception>
#include <string>

using namespace ftxui;

namespace {

constexpr std::size_t kShownMessages = 50;

void close_picker(TuiState& st) {
    st.picker_open = false;
    st.picker_confirm = false;
}

}  // namespace

void show_session(TuiState& st, Memory& memory) {
    const auto messages = memory.load_recent(kShownMessages);
    {
        std::lock_guard<std::mutex> lk(st.mu);
        st.lines.clear();
    }
    for (const auto& m : messages) st.add(m.role == "user" ? "user" : "luna", m.content);
    st.scroll = 0;
}

void open_session_picker(TuiDeps& d) {
    TuiState& st = d.st;
    try {
        st.sessions = d.memory.list_sessions();
    } catch (const std::exception& e) {
        st.add("error", e.what());
        return;
    }
    if (st.sessions.empty()) {
        st.add("info", "Belum ada sesi tersimpan.");
        return;
    }
    st.picker_sel = 0;
    for (std::size_t i = 0; i < st.sessions.size(); ++i) {
        if (st.sessions[i].id == d.memory.current_session()) st.picker_sel = static_cast<int>(i);
    }
    st.picker_open = true;
    st.picker_confirm = false;
}

void handle_session_picker(const Event& e, TuiDeps& d) {
    if (e.is_mouse()) return;   // gerakan mouse tidak boleh membatalkan konfirmasi
    TuiState& st = d.st;
    const int n = static_cast<int>(st.sessions.size());
    const bool confirming = st.picker_confirm;
    if (e != Event::CtrlD) st.picker_confirm = false;   // tombol lain = batal hapus

    try {
        const auto id = st.sessions[static_cast<std::size_t>(st.picker_sel)].id;
        if (e == Event::ArrowUp) {
            st.picker_sel = (st.picker_sel + n - 1) % n;
        } else if (e == Event::ArrowDown) {
            st.picker_sel = (st.picker_sel + 1) % n;
        } else if (e == Event::Escape) {
            close_picker(st);
        } else if (e == Event::Return) {
            close_picker(st);
            if (d.session.open_session(id)) show_session(st, d.memory);
        } else if (e == Event::CtrlD) {
            if (!confirming) {
                st.picker_confirm = true;
                return;
            }
            st.picker_confirm = false;
            const bool active = (id == d.memory.current_session());
            d.session.delete_session(id);
            if (active) show_session(st, d.memory);
            st.sessions = d.memory.list_sessions();
            if (st.sessions.empty()) close_picker(st);
            else st.picker_sel = std::min(st.picker_sel, static_cast<int>(st.sessions.size()) - 1);
        }
    } catch (const std::exception& ex) {
        close_picker(st);
        st.add("error", ex.what());
    }
}

Element session_picker_view(const TuiState& st) {
    Elements rows;
    for (std::size_t i = 0; i < st.sessions.size(); ++i) {
        const auto& s = st.sessions[i];
        const bool sel = static_cast<int>(i) == st.picker_sel;
        Element row = text((sel ? "> " : "  ") + s.title + "  (" +
                           std::to_string(s.messages) + " pesan, " +
                           s.updated_at.substr(0, 10) + ")");
        if (sel) row = row | bold | color(theme::accent) | focus;
        rows.push_back(row);
    }
    const Element hint =
        st.picker_confirm
            ? text("Ctrl+D sekali lagi untuk MENGHAPUS, tombol lain batal") | bold
            : text("Enter buka · Ctrl+D 2x hapus · Esc tutup") | color(theme::muted);
    return vbox({
               text("Sesi") | bold | color(theme::accent),
               separator(),
               vbox(std::move(rows)) | vscroll_indicator | yframe | size(HEIGHT, LESS_THAN, 12),
               separator(),
               hint,
           }) |
           border | size(WIDTH, GREATER_THAN, 52) | clear_under | center;
}