#include "tui/core/tool_picker.hpp"

#include "tools/tool_registry.hpp"
#include "tui/render/theme.hpp"

#include <algorithm>
#include <string>

using namespace ftxui;

namespace {

std::string active_count(const TuiState& st) {
    const auto on = std::count_if(st.tool_choices.begin(), st.tool_choices.end(),
                                  [](const auto& t) { return t.second; });
    return std::to_string(on) + " dari " + std::to_string(st.tool_choices.size()) + " tool aktif";
}

}  // namespace

void open_tool_picker(TuiDeps& d) {
    TuiState& st = d.st;
    st.tool_choices.clear();
    for (const auto& t : d.tools.list()) st.tool_choices.push_back({t.name, t.enabled});
    if (st.tool_choices.empty()) {
        st.add("info", "Tidak ada tool.");
        return;
    }
    st.tool_sel = 0;
    st.tool_open = true;
}

void handle_tool_picker(const Event& e, TuiDeps& d) {
    TuiState& st = d.st;
    const int n = static_cast<int>(st.tool_choices.size());
    if (e == Event::ArrowUp) {
        st.tool_sel = (st.tool_sel + n - 1) % n;
    } else if (e == Event::ArrowDown) {
        st.tool_sel = (st.tool_sel + 1) % n;
    } else if (e == Event::Character(" ") || e == Event::Return) {
        auto& [name, on] = st.tool_choices[static_cast<std::size_t>(st.tool_sel)];
        if (d.tools.set_enabled(name, !on)) on = !on;   // langsung berlaku
    } else if (e == Event::Escape) {
        st.tool_open = false;
        st.add("info", active_count(st) + ".");
    }
}

Element tool_picker_view(const TuiState& st) {
    Elements rows;
    for (std::size_t i = 0; i < st.tool_choices.size(); ++i) {
        const auto& [name, on] = st.tool_choices[i];
        const bool sel = static_cast<int>(i) == st.tool_sel;
        Element row = text(std::string(sel ? "> " : "  ") + (on ? "[x] " : "[ ] ") + name);
        if (sel) row = row | bold | color(theme::accent) | focus;
        else if (!on) row = row | color(theme::muted);
        rows.push_back(row);
    }
    return vbox({
               hbox({text("Tool") | bold | color(theme::accent), filler(),
                     text(active_count(st)) | color(theme::muted)}),
               separator(),
               vbox(std::move(rows)) | vscroll_indicator | yframe | size(HEIGHT, LESS_THAN, 15),
               separator(),
               text("↑↓ pilih · Space hidup/mati · Esc selesai") | color(theme::muted),
           }) |
           border | size(WIDTH, GREATER_THAN, 52) | clear_under | center;
}