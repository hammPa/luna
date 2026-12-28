#include "tui/core/pickers.hpp"

#include "app/model_switcher.hpp"
#include "tools/tool_registry.hpp"

#include <algorithm>
#include <exception>
#include <string>
#include <utility>

using ftxui::Event;

namespace {

constexpr std::size_t kShownMessages = 50;

void show(TuiState& st, ListPicker p) {
    p.open = true;
    st.picker = std::move(p);
}

std::string active_tools(const ListPicker& p) {
    const auto on = std::count_if(p.rows.begin(), p.rows.end(),
                                  [](const PickerRow& r) { return r.marked; });
    return std::to_string(on) + " dari " + std::to_string(p.rows.size()) + " aktif";
}

}  // namespace

void show_session(TuiState& st, Memory& memory) {
    const auto messages = memory.load_recent(kShownMessages);
    {
        std::lock_guard<std::mutex> lk(st.mu);
        st.lines.clear();
    }
    for (const auto& m : messages) st.add(m.role == "user" ? "user" : "luna", m.content);
    st.scroll = 0;
}

void open_session_picker(TuiDeps& d) {
    std::vector<SessionInfo> sessions;
    try {
        sessions = d.memory.list_sessions();
    } catch (const std::exception& e) {
        d.st.add("error", e.what());
        return;
    }
    if (sessions.empty()) {
        d.st.add("info", "Belum ada sesi tersimpan.");
        return;
    }
    ListPicker p;
    p.title = "Sesi";
    p.count = std::to_string(sessions.size()) + " sesi";
    p.keys = "Enter buka · Ctrl+D 2x hapus";
    for (const auto& s : sessions) {
        const bool active = s.id == d.memory.current_session();
        if (active) p.sel = static_cast<int>(p.rows.size());
        p.rows.push_back({s.title,
                          std::to_string(s.messages) + " pesan · " + s.updated_at.substr(0, 10),
                          "", active});
    }
    p.on_key = [sessions](const Event& e, TuiDeps& d2) {
        ListPicker& cur = d2.st.picker;
        const bool confirming = !cur.warning.empty();
        cur.warning.clear();  // tombol selain Ctrl+D membatalkan hapus
        const auto id = sessions[static_cast<std::size_t>(cur.sel)].id;
        if (e == Event::Return) {
            cur.open = false;
            if (d2.session.open_session(id)) show_session(d2.st, d2.memory);
        } else if (e == Event::CtrlD) {
            if (!confirming) {
                cur.warning = "Ctrl+D sekali lagi untuk MENGHAPUS, tombol lain batal";
                return;
            }
            const bool active = id == d2.memory.current_session();
            const int keep = cur.sel;
            d2.session.delete_session(id);
            if (active) show_session(d2.st, d2.memory);
            if (d2.memory.list_sessions().empty()) {
                d2.st.picker.open = false;
                return;
            }
            open_session_picker(d2);  // muat ulang daftar; `cur` diganti
            d2.st.picker.sel = std::min(keep, static_cast<int>(d2.st.picker.rows.size()) - 1);
        }
    };
    show(d.st, std::move(p));
}

void open_model_picker(TuiDeps& d) {
    if (!d.models || d.models->choices().empty()) {
        d.st.add("info", "Tidak ada pilihan model.");
        return;
    }
    const auto choices = d.models->choices();
    const int active = static_cast<int>(d.models->active());
    ListPicker p;
    p.title = "Model";
    p.count = std::to_string(choices.size()) + " pilihan";
    p.keys = "Enter pakai";
    p.sel = active;
    for (const auto& c : choices) {
        p.rows.push_back({c.model,
                          std::to_string(c.max_context) + " ctx · " +
                              std::to_string(c.history_limit) + " psn",
                          c.provider, static_cast<int>(p.rows.size()) == active});
    }
    p.on_key = [choices, active](const Event& e, TuiDeps& d2) {
        if (e != Event::Return) return;
        ListPicker& cur = d2.st.picker;
        cur.open = false;
        if (cur.sel == active) return;
        const auto i = static_cast<std::size_t>(cur.sel);
        const std::string err = d2.models->switch_to(i);
        if (err.empty()) d2.st.add("info", "Model aktif: " + d2.models->label());
        else d2.st.add("error", "Gagal ganti ke " + choices[i].provider + " · " +
                                    choices[i].model + ": " + err);
    };
    show(d.st, std::move(p));
}

void open_profile_picker(TuiDeps& d) {
    if (d.tools.profiles().empty()) {
        d.st.add("info", "Tidak ada profil di config.");
        return;
    }
    ListPicker p;
    p.title = "Profil";
    p.keys = "Enter pakai";
    for (const auto& [name, list] : d.tools.profiles()) {
        const bool all = list.size() == 1 && list[0] == "*";
        const bool active = name == d.tools.active_profile();
        if (active) p.sel = static_cast<int>(p.rows.size());
        p.rows.push_back(
            {name, all ? "semua tool" : std::to_string(list.size()) + " tool", "", active});
    }
    p.count = std::to_string(p.rows.size()) + " profil";
    p.on_key = [](const Event& e, TuiDeps& d2) {
        if (e != Event::Return) return;
        ListPicker& cur = d2.st.picker;
        cur.open = false;
        // Profil aktif pun dipakai ulang: mengembalikan tool yang diubah lewat /tool.
        const std::string name = cur.rows[static_cast<std::size_t>(cur.sel)].label;
        std::vector<std::string> unknown;
        if (!d2.tools.use_profile(name, unknown)) {
            d2.st.add("error", "Profil tidak ada: " + name);
            return;
        }
        std::string msg = "Profil '" + name + "' aktif.";
        for (const auto& t : unknown) msg += "\n(tool tidak terdaftar, dilewati: " + t + ")";
        d2.st.add("info", msg);
    };
    show(d.st, std::move(p));
}

void open_tool_picker(TuiDeps& d) {
    ListPicker p;
    p.title = "Tool";
    p.keys = "Space hidup/mati";
    p.toggles = true;
    for (const auto& t : d.tools.list()) p.rows.push_back({t.name, "", "", t.enabled});
    if (p.rows.empty()) {
        d.st.add("info", "Tidak ada tool.");
        return;
    }
    p.count = active_tools(p);
    p.on_key = [](const Event& e, TuiDeps& d2) {
        if (e != Event::Character(" ") && e != Event::Return) return;
        ListPicker& cur = d2.st.picker;
        PickerRow& row = cur.rows[static_cast<std::size_t>(cur.sel)];
        if (d2.tools.set_enabled(row.label, !row.marked)) row.marked = !row.marked;
        cur.count = active_tools(cur);  // langsung berlaku
    };
    show(d.st, std::move(p));
}