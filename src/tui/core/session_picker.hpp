#pragma once

// Daftar sesi di TUI: panah, Enter buka, Ctrl+D dua kali hapus, Esc tutup.

#include "tui/core/tui_events.hpp"

#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

void open_session_picker(TuiDeps& d);

// Dipanggil bila picker terbuka. Semua tombol ditelan.
void handle_session_picker(const ftxui::Event& e, TuiDeps& d);

ftxui::Element session_picker_view(const TuiState& st);

// Isi ulang layar chat dari sesi aktif.
void show_session(TuiState& st, Memory& memory);