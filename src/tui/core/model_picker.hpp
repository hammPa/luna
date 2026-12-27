#pragma once

// Daftar model di TUI: panah, Enter pakai, Esc tutup.

#include "tui/core/tui_events.hpp"

#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

void open_model_picker(TuiDeps& d);

// Dipanggil bila picker terbuka. Semua tombol ditelan.
void handle_model_picker(const ftxui::Event& e, TuiDeps& d);

ftxui::Element model_picker_view(const TuiState& st);