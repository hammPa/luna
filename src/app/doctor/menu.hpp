#pragma once

// Menu pilihan dengan panah, dipakai doctor.

#include "ftxui/component/component.hpp"
#include "ftxui/component/screen_interactive.hpp"
#include "ftxui/dom/elements.hpp"
#include "tui/render/theme.hpp"
#include "ftxui/screen/terminal.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace doctor {

// Indeks yang dipilih, atau -1 bila dibatalkan (Esc atau Ctrl+C).
inline int choose(const std::string& title, const std::vector<std::string>& items) {
    using namespace ftxui;

    auto screen = ScreenInteractive::TerminalOutput();
    screen.TrackMouse(false);   // roda mouse tetap menggulir terminal
    int selected = 0;
    bool accepted = false;

    MenuOption option = MenuOption::Vertical();
    option.on_enter = [&] {
        accepted = true;
        screen.ExitLoopClosure()();
    };
    option.entries_option.transform = [](const EntryState& s) {
        Element e = text((s.active ? "> " : "  ") + s.label);
        if (s.active) e = e | bold | color(theme::accent);
        return e;
    };
    auto menu = Menu(&items, &selected, option);

    auto view = Renderer(menu, [&] {
        const int rows = std::max(5, Terminal::Size().dimy - 4);
        const std::string pos =
            std::to_string(selected + 1) + "/" + std::to_string(items.size());
        return vbox({
            text(title) | bold | color(theme::accent),
            menu->Render() | vscroll_indicator | frame | size(HEIGHT, LESS_THAN, rows),
            text(pos + " · ↑/↓ pilih · Enter buka · Esc kembali") | color(theme::muted),
        });
    });
    auto app = CatchEvent(view, [&](const Event& e) {
        if (e != Event::Escape) return false;
        screen.ExitLoopClosure()();
        return true;
    });

    screen.Loop(app);
    return accepted ? selected : -1;
}

}  // namespace doctor