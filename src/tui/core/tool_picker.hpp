#pragma once

// Daftar tool di TUI: panah, Space atau Enter hidup/mati, Esc selesai.

#include "tui/core/tui_events.hpp"

#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

void open_tool_picker(TuiDeps& d);

// Dipanggil bila picker terbuka. Semua tombol ditelan.
void handle_tool_picker(const ftxui::Event& e, TuiDeps& d);

ftxui::Element tool_picker_view(const TuiState& st);