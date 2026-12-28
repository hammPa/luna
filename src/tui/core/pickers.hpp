#pragma once

// Isi dan aksi tiap daftar pilihan: sesi, model, profil, tool.

#include "tui/core/tui_events.hpp"

void open_session_picker(TuiDeps& d);
void open_model_picker(TuiDeps& d);
void open_profile_picker(TuiDeps& d);
void open_tool_picker(TuiDeps& d);

// Isi ulang layar chat dari sesi aktif.
void show_session(TuiState& st, Memory& memory);