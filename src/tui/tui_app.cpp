#include "tui/tui_app.hpp"

#include "app/chat_session.hpp"
#include "app/model_switcher.hpp"
#include "memory/memory.hpp"
#include "tui/render/theme.hpp"
#include "tui/core/tui_events.hpp"
#include "tui/tui_prompter.hpp"
#include "tui/core/tui_state.hpp"
#include "tui/core/tui_view.hpp"
#include "tui/core/session_picker.hpp"
#include "tools/tool_registry.hpp"
#include "memory/reminders.hpp"
#include "utils/log.hpp"


#include "ftxui/component/component.hpp"
#include "ftxui/component/screen_interactive.hpp"
#include "ftxui/dom/elements.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>
#include <cstdint>
#include "platform/null_device.hpp"

using namespace ftxui;

int run_tui(ChatSession& session, Memory& memory, TuiPrompter& prompter,
            const std::string& status, ToolRegistry& tools, int history_max,
            ModelSwitcher* models, Reminders* reminders) {
    // Semua penulis std::cerr (peringatan di mana pun) tidak boleh merusak layar.
    std::ofstream devnull(kNullDevice);
    std::streambuf* old_err = std::cerr.rdbuf(devnull.rdbuf());

    auto screen = ScreenInteractive::Fullscreen();

    TuiState st;
    st.history_max = static_cast<std::size_t>(history_max);
    std::thread worker;

    auto refresh = [&] { screen.PostEvent(Event::Custom); };

    prompter.set_notifier(refresh);
    session.set_notice([&](const std::string& m) { st.set_notice(m); refresh(); });
    session.set_tool_event([&](const ToolEvent& e) {
        st.add("info", format_tool_event(e));
        refresh();
    });

    try {
        show_session(st, memory);
    } catch (const std::exception& e) {
        logger::warn("db", std::string("gagal menampilkan sesi: ") + e.what());
    }
    st.add("info", "Riwayat dimuat: " + std::to_string(session.history_size()) +
                   " pesan. Perintah: /new, /session, /help, exit");

    InputOption input_opt;
    input_opt.cursor_position = &st.cursor;
    input_opt.transform = [&st](InputState state) {
        Element e = state.element | color(theme::fg) | bgcolor(theme::input_bg);
        if (state.is_placeholder || st.busy) e = e | dim;   // placeholder dan saat sibuk lebih redup
        return e;
    };
    auto input_box = Input(&st.input, "ketik pesan...", input_opt);

    auto view = Renderer(input_box, [&] {
        std::size_t on = 0;
        for (const auto& t : tools.list()) if (t.enabled) ++on;
        std::string head = models ? models->label() : status;
        head += " · " + std::to_string(on) + " tool";
        if (!tools.active_profile().empty()) head += " · profil " + tools.active_profile();
        return render_screen(st, session, prompter, head, input_box->Render());
    });

    TuiDeps deps{session, memory, prompter, st, refresh,
                 [&] { screen.ExitLoopClosure()(); }, worker, tools, models};
    auto app = CatchEvent(view, [&](Event e) { return handle_event(e, deps); });

    // Menggerakkan indikator berputar saat sibuk, dan membunyikan pengingat yang jatuh tempo.
    std::thread ticker([&] {
        int tick = 0;
        bool warned = false;
        while (!st.quit) {
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
            if (st.busy) {
                ++st.frame;
                refresh();
            }
            if (reminders && ++tick % 7 == 0) {   // sekitar tiap 1 detik
                try {
                    const std::int64_t now = reminder_now();
                    const auto due = reminders->take_due(now);
                    for (const auto& r : due) st.add("info", format_reminder(r, now));
                    if (!due.empty()) {
                        logger::info("reminder", "berbunyi jumlah=" + std::to_string(due.size()));
                        refresh();
                    }
                } catch (const std::exception& e) {
                    if (!warned) {
                        logger::warn("reminder", std::string("gagal memeriksa: ") + e.what());
                        warned = true;
                    }
                }
            }
        }
    });

    screen.Loop(app);

    st.quit = true;
    prompter.close();                 // izin yang menunggu = ditolak
    if (st.busy) std::cout << "Menunggu permintaan yang sedang berjalan selesai...\n";
    if (worker.joinable()) worker.join();
    session.set_notice(nullptr);      // callback merujuk st lokal
    session.set_tool_event(nullptr);  // callback merujuk st lokal
    ticker.join();
    prompter.set_notifier(nullptr);

    std::cerr.rdbuf(old_err);
    std::cout << "Sampai jumpa.\n";
    return 0;
}