#pragma once

// Daftar profil tool di TUI: panah, Enter pakai, Esc tutup.

#include "tui/core/tui_events.hpp"

#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

void open_profile_picker(TuiDeps& d);

// Dipanggil bila picker terbuka. Semua tombol ditelan.
void handle_profile_picker(const ftxui::Event& e, TuiDeps& d);

ftxui::Element profile_picker_view(const TuiState& st);