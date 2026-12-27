#pragma once

// Satu daftar pilihan untuk semua picker: navigasi, gulir, dan tampilan.

#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

#include <functional>
#include <string>
#include <vector>

struct TuiDeps;

struct PickerRow {
    std::string label;
    std::string info;              // rata kanan
    std::string group;             // judul kelompok, boleh kosong
    bool marked = false;           // yang sedang aktif / hidup
};

struct ListPicker {
    bool open = false;
    bool toggles = false;          // true: tanda ●/○ untuk tiap baris
    int sel = 0;
    std::string title;
    std::string count;             // di kanan judul
    std::string keys;              // petunjuk, mis. "Enter pakai"
    std::string warning;           // menggantikan petunjuk bila terisi
    std::vector<PickerRow> rows;
    // Menerima semua tombol selain panah dan Esc.
    std::function<void(const ftxui::Event&, TuiDeps&)> on_key;
};

// Semua tombol ditelan selama daftar terbuka.
void handle_list_picker(ListPicker& p, const ftxui::Event& e, TuiDeps& d);

ftxui::Element list_picker_view(const ListPicker& p);