#include "tui/core/profile_picker.hpp"

#include "tools/tool_registry.hpp"
#include "tui/render/theme.hpp"

#include <string>
#include <vector>

using namespace ftxui;

void open_profile_picker(TuiDeps& d) {
    TuiState& st = d.st;
    if (d.tools.profiles().empty()) {
        st.add("info", "Tidak ada profil di config.");
        return;
    }
    st.profile_choices.clear();
    st.profile_sel = 0;
    st.profile_active = -1;
    for (const auto& [name, list] : d.tools.profiles()) {
        const bool all = list.size() == 1 && list[0] == "*";
        if (name == d.tools.active_profile()) {
            st.profile_active = static_cast<int>(st.profile_choices.size());
            st.profile_sel = st.profile_active;
        }
        st.profile_choices.push_back(
            {name, all ? "semua tool" : std::to_string(list.size()) + " tool"});
    }
    st.profile_open = true;
}

void handle_profile_picker(const Event& e, TuiDeps& d) {
    TuiState& st = d.st;
    const int n = static_cast<int>(st.profile_choices.size());
    if (e == Event::ArrowUp) {
        st.profile_sel = (st.profile_sel + n - 1) % n;
    } else if (e == Event::ArrowDown) {
        st.profile_sel = (st.profile_sel + 1) % n;
    } else if (e == Event::Escape) {
        st.profile_open = false;
    } else if (e == Event::Return) {
        // Profil aktif pun dipakai ulang: mengembalikan tool yang diubah lewat /tool.
        st.profile_open = false;
        const std::string name = st.profile_choices[static_cast<std::size_t>(st.profile_sel)].first;
        std::vector<std::string> unknown;
        if (!d.tools.use_profile(name, unknown)) {
            st.add("error", "Profil tidak ada: " + name);
            return;
        }
        std::string msg = "Profil '" + name + "' aktif.";
        for (const auto& t : unknown) msg += "\n(tool tidak terdaftar, dilewati: " + t + ")";
        st.add("info", msg);
    }
}

Element profile_picker_view(const TuiState& st) {
    Elements rows;
    for (std::size_t i = 0; i < st.profile_choices.size(); ++i) {
        const auto& [name, info] = st.profile_choices[i];
        const bool sel = static_cast<int>(i) == st.profile_sel;
        const bool active = static_cast<int>(i) == st.profile_active;
        Element row = hbox({
            text(std::string(sel ? "> " : "  ") + (active ? "● " : "  ") + name),
            filler(),
            text("  " + info + " "),
        });
        if (sel) row = row | bold | color(theme::accent) | focus;
        rows.push_back(row);
    }
    return vbox({
               text("Profil") | bold | color(theme::accent),
               separator(),
               vbox(std::move(rows)) | vscroll_indicator | yframe | size(HEIGHT, LESS_THAN, 12),
               separator(),
               text("↑↓ pilih · Enter pakai · Esc tutup") | color(theme::muted),
           }) |
           border | size(WIDTH, GREATER_THAN, 52) | clear_under | center;
}