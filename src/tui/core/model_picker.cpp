#include "tui/core/model_picker.hpp"

#include "app/model_switcher.hpp"
#include "tui/render/theme.hpp"

#include <exception>
#include <string>

using namespace ftxui;

void open_model_picker(TuiDeps& d) {
    TuiState& st = d.st;
    if (!d.models || d.models->choices().empty()) {
        st.add("info", "Tidak ada pilihan model.");
        return;
    }
    st.model_choices = d.models->choices();
    st.model_active = static_cast<int>(d.models->active());
    st.model_sel = st.model_active;
    st.model_open = true;
}

void handle_model_picker(const Event& e, TuiDeps& d) {
    TuiState& st = d.st;
    const int n = static_cast<int>(st.model_choices.size());
    if (e == Event::ArrowUp) {
        st.model_sel = (st.model_sel + n - 1) % n;
    } else if (e == Event::ArrowDown) {
        st.model_sel = (st.model_sel + 1) % n;
    } else if (e == Event::Escape) {
        st.model_open = false;
    } else if (e == Event::Return) {
        st.model_open = false;
        if (st.model_sel == st.model_active) return;
        const auto& c = st.model_choices[static_cast<std::size_t>(st.model_sel)];
        try {
            const std::string err = d.models->switch_to(static_cast<std::size_t>(st.model_sel));
            if (err.empty()) st.add("info", "Model aktif: " + d.models->label());
            else st.add("error", "Gagal ganti ke " + c.provider + " · " + c.model + ": " + err);
        } catch (const std::exception& ex) {
            st.add("error", ex.what());
        }
    }
}

Element model_picker_view(const TuiState& st) {
    Elements rows;
    std::string provider;
    for (std::size_t i = 0; i < st.model_choices.size(); ++i) {
        const auto& c = st.model_choices[i];
        if (i == 0 || c.provider != provider) {
            provider = c.provider;
            rows.push_back(text("  " + provider) | color(theme::muted));
        }
        const bool sel = static_cast<int>(i) == st.model_sel;
        const bool active = static_cast<int>(i) == st.model_active;
        Element row = hbox({
            text(std::string(sel ? "> " : "  ") + (active ? "● " : "  ") + c.model),
            filler(),
            text("  ctx " + std::to_string(c.max_context) + " · " +
                 std::to_string(c.history_limit) + " psn "),
        });
        if (sel) row = row | bold | color(theme::accent) | focus;
        rows.push_back(row);
    }
    return vbox({
               text("Model") | bold | color(theme::accent),
               separator(),
               vbox(std::move(rows)) | vscroll_indicator | yframe | size(HEIGHT, LESS_THAN, 12),
               separator(),
               text("↑↓ pilih · Enter pakai · Esc tutup") | color(theme::muted),
           }) |
           border | size(WIDTH, GREATER_THAN, 52) | clear_under | center;
}