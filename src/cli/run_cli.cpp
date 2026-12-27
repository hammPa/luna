#include "cli/run_cli.hpp"

#include "app/commands.hpp"
#include "utils/cancel.hpp"
#include "utils/ctx_format.hpp"
#include "utils/log.hpp"
#include "utils/markdown_ansi.hpp"
#include "memory/reminders.hpp"

#include "platform/terminal.hpp"

#include <atomic>
#include <csignal>
#include <exception>
#include <iostream>
#include <string>

namespace {

std::atomic<bool>* g_cancel = nullptr;
volatile std::sig_atomic_t g_busy = 0;

// Ctrl+C: saat menunggu jawaban = batalkan giliran. Saat menunggu input,
// getline terputus (tanpa SA_RESTART) dan loop keluar rapi.
void on_sigint(int) {
    if (g_busy && g_cancel) g_cancel->store(true);
}

}  // namespace

int run_cli(const LLMBackend& backend, const Config& cfg,
            ChatSession& session, Memory& memory, ToolRegistry& tools,
            ModelSwitcher& models, Reminders* reminders) {
    std::cout << "Backend: " << backend.name() << " | Model: " << cfg.model
              << " | Riwayat dimuat: " << session.history_size() << " pesan"
              << "\nPerintah: /new, /session, /help, exit\n";

    g_cancel = session.cancel_flag();
    session.set_notice([](const std::string& m) {
        if (!m.empty()) std::cout << "\x1b[2m" << m << "\x1b[0m\n" << std::flush;
    });
    session.set_tool_event([](const ToolEvent& e) {
        std::cout << "\x1b[2m" << format_tool_event(e) << "\x1b[0m\n" << std::flush;
    });
    install_sigint_handler(on_sigint);

    // Untuk /session delete.
    const ConfirmFn confirm = [](const std::string& question) {
        std::cout << question << " [y/N] " << std::flush;
        std::string answer;
        return std::getline(std::cin, answer) && (answer == "y" || answer == "Y");
    };

    std::string line;
    while (true) {
        if (reminders) {
            try {
                const std::int64_t now = reminder_now();
                for (const auto& r : reminders->take_due(now)) {
                    std::cout << "\x1b[1m" << format_reminder(r, now) << "\x1b[0m\n";
                }
            } catch (const std::exception& e) {
                logger::warn("reminder", std::string("gagal memeriksa: ") + e.what());
            }
        }
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (line == "exit" || line == "quit") break;
        if (line.empty()) continue;

        if (line[0] == '/' &&
            handle_command(line, memory, session, std::cout, &tools, &models, confirm)) continue;

        g_busy = 1;
        try {
            // std::cout << session.send(line) << "\n\n";
            const std::string reply = session.send(line);
            std::cout << (stdout_is_tty() ? md::to_ansi(reply) : reply) << "\n";
            std::cout << "\x1b[2m[" << ctx_fmt::summary(session.ctx_used(), session.ctx_max(),
                                                        session.ctx_estimated())
                      << "]\x1b[0m\n\n";
        } catch (const CancelledError&) {
            std::cout << "Dibatalkan.\n\n";
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << '\n';
        }
        g_busy = 0;
    }

    logger::info("app", "berhenti");
    std::cout << "Sampai jumpa.\n";
    return 0;
}