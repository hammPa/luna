#include "app/chat_session.hpp"
#include "utils/log.hpp"
#include "utils/ctx_format.hpp"
#include "utils/cancel.hpp"
#include "platform/local_time.hpp"

#include <chrono>
#include <ctime>
#include <string>
#include <utility>

namespace {

// Perkiraan kasar ukuran yang dikirim: isi pesan + argumen tool + schema.
int estimate_context(const std::vector<Message>& history, const nlohmann::json& schema) {
    std::size_t bytes = schema.dump(-1, ' ', false,
                                    nlohmann::json::error_handler_t::replace).size();
    for (const auto& m : history) {
        bytes += m.content.size() + m.name.size();
        for (const auto& c : m.tool_calls) {
            bytes += c.name.size() + c.arguments.dump(
                -1, ' ', false, nlohmann::json::error_handler_t::replace).size();
        }
    }
    return ctx_fmt::estimate_tokens(bytes);
}

// Status dari teks hasil tool. Penolakan gerbang izin: lihat permission.cpp.
std::string classify_tool_result(const std::string& r) {
    if (r.rfind("Error", 0) == 0) return "gagal";
    if (r.rfind("User menolak", 0) == 0 || r.rfind("Ditolak oleh kebijakan", 0) == 0) {
        return "ditolak";
    }
    return "ok";
}

// "Kamis 2026-12-10 14:05", waktu lokal, dibulatkan ke menit.
std::string now_line() {
    static const char* const kHari[] = {"Minggu", "Senin", "Selasa", "Rabu",
                                        "Kamis", "Jumat", "Sabtu"};
    const std::time_t t = std::time(nullptr);
    const std::tm tm = local_time(t);
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M", &tm);
    return std::string(kHari[tm.tm_wday]) + " " + buf + " (waktu lokal)";
}

bool is_blank(const std::string& s) {
    return s.find_first_not_of(" \t\r\n") == std::string::npos;
}

}  // namespace

ChatSession::ChatSession(const Config& cfg, LLMBackend& backend, Memory& memory,
                         ToolRegistry& tools)
    : cfg_(cfg), backend_(&backend), memory_(memory), tools_(tools) {
    history_.push_back(make_msg("system", cfg_.system_prompt));
    backend_->set_cancel_flag(&cancel_);
}

void ChatSession::load() {
    for (auto& m : memory_.load_recent(cfg_.history_limit)) {
        history_.push_back(std::move(m));
    }
    trim_history();
}

void ChatSession::trim_history() {
    // Potong yang tertua (indeks 1); system prompt di indeks 0 dipertahankan.
    while (history_.size() - 1 > cfg_.history_limit) {
        history_.erase(history_.begin() + 1);
    }
    // Pesan tertua setelah system harus berperan "user".
    while (history_.size() > 1 && history_[1].role != "user") {
        history_.erase(history_.begin() + 1);
    }
}

std::string ChatSession::build_system_prompt() {
    std::string out = cfg_.system_prompt;
    out += "\n\nSekarang: " + now_line();

    // if (!tools_.empty()) {
    //     out += "\n\nTool yang tersedia:\n" + tools_.describe_all();
    // }

    std::vector<std::pair<std::string, std::string>> facts;
    try {
        facts = memory_.all_facts();
    } catch (const std::exception& e) {
        // std::cerr << "Peringatan: gagal membaca fakta: " << e.what() << '\n';
        logger::warn("db", std::string("gagal membaca fakta: ") + e.what());
    }
    if (!facts.empty()) {
        out += "\n\nFakta tentang pengguna:\n";
        for (const auto& [k, v] : facts) {
            out += "- " + k + ": " + v + "\n";
        }
    }
    return out;
}

void ChatSession::save_turn(const std::string& user, const std::string& reply) {
    // Hanya user dan jawaban akhir yang disimpan. Pesan perantara tool
    // hidup di RAM selama giliran ini. Gagal simpan tidak mematikan chat.
    try {
        memory_.add_turn(user, reply);
    } catch (const std::exception& e) {
        logger::warn("db", std::string("gagal menyimpan: ") + e.what());
        if (notice_) notice_("gagal menyimpan ke database, lihat log");
    }
}

std::string ChatSession::send(const std::string& user_text) {
    cancel_ = false;
    history_[0].content = build_system_prompt();

    // Trim hanya di awal giliran. Jangan di tengah loop tool, karena
    // pesan "tool" tanpa assistant pemintanya akan ditolak API.
    trim_history();

    const std::size_t start = history_.size();  // titik rollback
    history_.push_back(make_msg("user", user_text));

    std::string done;       // ringkasan tool yang sudah dijalankan giliran ini
    std::string last_call;  // nama + argumen panggilan tool terakhir
    bool retried = false;   // jawaban kosong sudah pernah diulang

    try {
        for (int round = 0; round < kMaxToolRounds; ++round) {
            if (cancel_) throw CancelledError();
            const auto t0 = std::chrono::steady_clock::now();

            // Putaran terakhir tanpa tool: model harus menjawab.
            const bool last = (round == kMaxToolRounds - 1);
            const auto schema = last ? nlohmann::json::array() : tools_.schema();
            LLMResponse r = backend_->chat(history_, schema);

            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::steady_clock::now() - t0).count();
            logger::info("llm", "chat round=" + std::to_string(round) +
                                " ms=" + std::to_string(ms) +
                                " tool_calls=" + std::to_string(r.toolcalls.size()) +
                                " text_bytes=" + std::to_string(r.text.size()));

            if (cancel_) throw CancelledError();   // balasan datang tepat saat batal: buang

            // Catat ukuran konteks yang dipakai. Jika provider tidak mengirim usage,
            if (r.prompt_tokens > 0) {
                ctx_used_ = r.prompt_tokens;
                ctx_estimated_ = false;
            } else {
                ctx_used_ = estimate_context(history_, schema);
                ctx_estimated_ = true;
            }

            if (!r.wants_toolcall() || last) {
                std::string reply = r.text;
                if (is_blank(reply)) {
                    if (!retried && !last) {
                        retried = true;
                        if (notice_) notice_("jawaban kosong, mencoba lagi...");
                        continue;
                    }
                    if (done.empty()) {  // tidak ada aksi: jangan simpan apa pun
                        history_.resize(start);
                        return "(model tidak memberi jawaban, coba kirim ulang)";
                    }
                    // Aksi sudah terjadi: catat, supaya tidak diulang di giliran berikutnya.
                    reply = "(model tidak memberi jawaban) Sudah dijalankan:" + done;
                }
                if (notice_) notice_("");
                history_.push_back(make_msg("assistant", reply));
                save_turn(user_text, reply);
                return reply;
            }

            // Assistant meminta tool: simpan permintaannya di history.
            Message a = make_msg("assistant", r.text);
            a.tool_calls = r.toolcalls;
            history_.push_back(std::move(a));

            // Jalankan tiap tool (gerbang permission ada di registry).
            for (const auto& c : r.toolcalls) {
                if (cancel_) throw CancelledError();
                const std::string key =
                    c.name + c.arguments.dump(-1, ' ', false,
                                              nlohmann::json::error_handler_t::replace);
                if (key == last_call) {
                    Message t = make_msg("tool",
                        "Panggilan ini baru saja dilakukan dan TIDAK diulang. "
                        "Jangan panggil lagi; berikan jawaban akhir.");
                    t.tool_call_id = c.id;
                    t.name = c.name;
                    history_.push_back(std::move(t));
                    continue;
                }
                last_call = key;
                if (notice_) notice_("menjalankan " + c.name + "...");

                const auto t_tool = std::chrono::steady_clock::now();
                std::string result = tools_.run(c.name, c.arguments);

                const auto tool_ms = static_cast<long long>(
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - t_tool).count());
                if (notice_) notice_("");
                if (tool_cb_) tool_cb_({c.name, classify_tool_result(result), tool_ms});

                done += "\n- " + c.name + ": " + result.substr(0, result.find('\n'));

                Message t = make_msg("tool", std::move(result));
                t.tool_call_id = c.id;
                t.name = c.name;
                history_.push_back(std::move(t));
            }
        }
    } catch (const CancelledError&) {
        logger::info("llm", "giliran dibatalkan");
        history_.resize(start);
        throw;
    } catch (const std::exception& e) {
        logger::error("llm", e.what());
        history_.resize(start);
        throw;
    } catch (...) {
        history_.resize(start);
        throw;
    }

    // Tidak tercapai: putaran terakhir selalu mengembalikan jawaban.
    history_.resize(start);
    throw std::runtime_error("Giliran berakhir tanpa jawaban.");
}

void ChatSession::clear() {
    memory_.clear_messages();   // DB dulu: kalau gagal, RAM tidak berubah
    history_.resize(1);         // sisakan system prompt di indeks 0
    ctx_used_ = -1;             // konteks sudah kosong; angka lama tidak berlaku
}

// Ganti isi RAM dengan riwayat sesi aktif.
void ChatSession::reload() {
    history_.resize(1);
    ctx_used_ = -1;
    load();
}

void ChatSession::new_session() {
    memory_.new_session();
    reload();
}

bool ChatSession::open_session(std::int64_t id) {
    if (!memory_.open_session(id)) return false;
    reload();
    return true;
}

bool ChatSession::delete_session(std::int64_t id) {
    const bool active = (id == memory_.current_session());
    if (!memory_.delete_session(id)) return false;
    if (active) reload();
    return true;
}

void ChatSession::set_backend(LLMBackend& backend) {
    backend_ = &backend;
    backend_->set_cancel_flag(&cancel_);
    backend_->set_notice_callback(notice_);
    ctx_used_ = -1;             // angka konteks milik model lama tidak berlaku
    ctx_estimated_ = false;

    // Data tambahan tool call milik provider lama jangan terkirim ke provider baru.
    for (auto& m : history_) {
        for (auto& c : m.tool_calls) c.extra = nullptr;
    }
    trim_history();             // history_limit model baru bisa lebih kecil
}

void ChatSession::set_notice(std::function<void(const std::string&)> f) {
    notice_ = std::move(f);
    backend_->set_notice_callback(notice_);
}

void ChatSession::set_tool_event(ToolEventFn f) {
    tool_cb_ = std::move(f);
}