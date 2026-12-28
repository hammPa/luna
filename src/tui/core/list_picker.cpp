#include "tui/core/list_picker.hpp"

#include "tui/core/tui_events.hpp"
#include "tui/render/theme.hpp"

#include <exception>

using namespace ftxui;

void handle_list_picker(ListPicker& p, const Event& e, TuiDeps& d) {
    if (e.is_mouse() || p.rows.empty()) return;  // mouse tidak boleh membatalkan konfirmasi
    const int n = static_cast<int>(p.rows.size());
    if (e == Event::ArrowUp || e == Event::ArrowDown) {
        p.sel = (p.sel + (e == Event::ArrowUp ? n - 1 : 1)) % n;
        p.warning.clear();
    } else if (e == Event::Escape) {
        p.open = false;
    } else if (p.on_key) {
        // Salin dulu: on_key boleh membuka ulang atau mengganti picker.
        const auto on_key = p.on_key;
        try {
            on_key(e, d);
        } catch (const std::exception& ex) {
            p.open = false;
            d.st.add("error", ex.what());
        }
    }
}

Element list_picker_view(const ListPicker& p) {
    Elements rows;
    std::string group;
    for (std::size_t i = 0; i < p.rows.size(); ++i) {
        const PickerRow& r = p.rows[i];
        const bool sel = static_cast<int>(i) == p.sel;
        if (!r.group.empty() && r.group != group) {
            group = r.group;
            if (i > 0) rows.push_back(text(""));
            rows.push_back(text("  " + group) | bold | color(theme::muted));
        }
        const std::string mark = r.marked ? "● " : (p.toggles ? "○ " : "  ");
        Element row = hbox({
            text(sel ? "▌" : " ") | color(theme::accent),
            text(mark) | color(r.marked ? theme::luna_c : theme::muted),
            text(r.label) | color(p.toggles && !r.marked ? theme::muted : theme::fg),
            filler(),
            text("  " + r.info + " ") | color(theme::muted),
        });
        if (sel) row = row | bold | bgcolor(theme::input_bg) | focus;
        rows.push_back(row);
    }

    const Element footer =
        p.warning.empty()
            ? text(" ↑↓ pilih · " + p.keys + " · Esc tutup ") | color(theme::muted)
            : text(" " + p.warning + " ") | bold | color(theme::warn_c);

    const Element title = hbox({
        text(" " + p.title + " ") | bold | color(theme::accent),
        filler(),
        text(" " + p.count + " ") | color(theme::muted),
    });

    return window(title, vbox({
                             text(""),
                             vbox(std::move(rows)) | vscroll_indicator | yframe |
                                 size(HEIGHT, LESS_THAN, 16),
                             text(""),
                             footer,
                         }),
                  ROUNDED) |
           size(WIDTH, GREATER_THAN, 56) | clear_under | center;
}