# Arsitektur

## Struktur proyek

```
luna/
├── CMakeLists.txt
├── config.example.json
├── tests/                  tes otomatis (doctest), lihat docs/testing.md
├── third_party/            nlohmann/json.hpp, SQLiteCpp/
└── src/
    ├── main.cpp            pemilihan mode, wiring objek
    ├── app/                ChatSession (loop chat + tool), commands, register_tools, model_switcher
    │   └── doctor/       menu, cek API key, tambah aplikasi
    ├── cli/                run_cli (mode --cli)
    ├── llm/                tipe, interface LLMBackend, factory
    │   └── openai/       openai_backend, openai_http (error HTTP, retry), openai_format (konversi pesan dan tool)
    ├── memory/             Memory (SQLite: messages, facts), Reminders (pengingat)
    ├── search/             SearchProvider, TavilyProvider, search_factory
    ├── tools/              Tool, ToolRegistry, PermissionGate, PathGuard, Prompter, FileSink, FileBlocklist
    │   └── builtin/
    │       ├── files/    list_dir, read_file, create_file, patch_file, write_file,
    │       │             delete_file, search_files, send_file, create_dir, append_file,
    │       │             move_file, grep_files
    │       ├── system/   get_time, open_url, open_app, close_app, calculator, system_info, volume,
    │       │             reminder_tools (set/list/cancel)
    │       ├── window/   switch_workspace, list_windows, focus_window, close_window
    │       └── web/      weather, search_web
    ├── telegram/           client, prompter, loop, file_sink, telegram_format
    ├── auth/               TotpVerifier
    ├── platform/           local_time, process, sysinfo, terminal, null_device, app_control, totp_code, path_rules (masing-masing dengan varian _posix dan _win)
    ├── tui/                tui_app, tui_prompter
    │   ├── core/         tui_state, tui_events, tui_view
    │   ├── render/       tui_render, tui_markdown, tui_wrap, tui_utf8, tui_text, theme
    │   └── input/        slash_menu, clipboard, input_history, copy_command
    └── utils/              http (post, post_multipart, get), config, log, string_utils, format_utils, ctx_format, markdown, markdown_ansi, cancel
        └── config/       reject_old, apps, profiles, telegram, providers, search, misc (header per bagian load_config)
```

Aturan dependensi: `llm/` tidak mengenal `memory/`, `tools/`, atau `telegram/`. Format khusus provider hanya ada di folder provider-nya (`llm/openai/`). Detail provider tidak boleh bocor ke `main.cpp`.
`search/` tidak mengenal `tools/`, `memory/`, atau `telegram/`. Format khusus provider pencarian hanya ada di file provider-nya.

## Menambah tool baru

1. Buat class turunan `Tool` dan letakkan di `src/tools/builtin/<kategori>/` dengan `name`, `description`, `parameters` (JSON schema), `risk(args)`, `describe(args)`, dan `execute(args)`.
2. Include di `builtin_tools.hpp`
3. Daftarkan di `app/register_tools.cpp`, pada fungsi `register_*_tools` yang sesuai: `registry.add(std::make_unique<NamaTool>(...))`. Untuk tool yang butuh program luar, daftarkan hanya jika programnya ada.

Daftar tool di system prompt dan schema untuk model dibuat otomatis dari registry. Gate permission otomatis berlaku. Argumen dari model tidak tepercaya: validasi dengan `arg_string`, dan pakai `PathGuard` untuk semua path.

## Menambah backend LLM

Buat folder `llm/<nama>/` berisi class turunan `LLMBackend` dan file bantunya (ikuti pola `llm/openai/`: backend, bantu HTTP, konversi format), lalu tambahkan satu cabang di `backend_factory.cpp`. `main` tidak berubah. Provider dan model baru cukup didaftarkan di `providers` pada `config.json`; `/model` memakai daftar itu lewat antarmuka `ModelSwitcher` (diimplementasikan `App` di `main.cpp`), jadi `commands.cpp` tidak mengenal `backend_factory`.

## Retry rate limit dan kabar status

Retry hidup di `OpenAIBackend::chat`, jadi berlaku sama di TUI, CLI, dan Telegram. Respons 429, atau 503 dari router yang membungkus 429, diulang maksimal 2 kali. Waktu tunggu dibaca dari pesan server ("try again in Ns"); tanpa petunjuk dipakai 2 detik lalu 4 detik. Tunggu lebih dari 20 detik berarti menyerah dan error biasa dilempar. Tunggu dipecah per 100 ms dan memeriksa cancel flag, sehingga Esc atau Ctrl+C membatalkannya dengan `CancelledError`. Request yang kena 429 ditolak sebelum diproses, jadi mengirim ulang tidak punya efek samping dan tidak perlu konfirmasi.

Backend tidak boleh mengenal UI, jadi kabar status lewat callback:

- `LLMBackend::set_notice_callback(f)`: backend memanggil `f("kena rate limit, coba ulang 1/2 dalam N dtk...")` sebelum menunggu, dan `f("")` setelah selesai. Bawaannya kosong (backend lain boleh mengabaikan).
- `ChatSession::set_notice(f)`: UI memasang `f` di session, bukan langsung ke backend. Session menyimpan salinannya dan meneruskannya ke backend aktif. Saat `/model` mengganti backend, `set_backend` memasang salinan itu ke backend baru, sama seperti cancel flag. Tanpa salinan, callback hilang setelah ganti model.
- Callback dipanggil dari thread kerja. TUI menyimpan teksnya di `TuiState` (dengan mutex sendiri) lalu meminta gambar ulang; CLI mencetak satu baris redup; Telegram tidak memasang callback.
- Callback di TUI merujuk state lokal `run_tui`, jadi dilepas (`set_notice(nullptr)`) sebelum `run_tui` selesai.

Selain itu, `dump()` JSON yang dikirim ke LLM memakai `error_handler_t::replace`, sehingga byte UTF-8 rusak menjadi karakter pengganti dan tidak melempar `type_error.316`.

## Jejak aktivitas tool

`ChatSession` melaporkan tiap pemanggilan tool lewat dua callback yang dipasang UI, supaya `tools/` tetap tidak mengenal `tui/`:

- `set_notice` (yang sama dengan kabar retry): dipanggil dengan "menjalankan nama..." sebelum `ToolRegistry::run` dan dengan string kosong sesudahnya. `busy_row` menampilkannya.
- `set_tool_event`: dipanggil sekali per tool dengan `ToolEvent{name, status, ms}`. `format_tool_event` (di `chat_session.hpp`) membuat teksnya. TUI menaruhnya sebagai baris `info`, CLI mencetak baris redup, Telegram tidak memasang callback.

Status diturunkan dari teks hasil tool karena `ToolRegistry::run` hanya mengembalikan teks: awalan `Error` = `gagal`; awalan `User menolak` atau `Ditolak oleh kebijakan` (teks dari `PermissionGate`) = `ditolak`; selain itu `ok`. Kalau teks penolakan di `permission.cpp` diubah, `classify_tool_result` di `chat_session.cpp` harus ikut diubah. Seperti kabar retry, `set_tool_event` tidak ikut `set_backend` karena tidak bergantung pada backend, dan harus dilepas (`nullptr`) sebelum `run_tui` selesai karena merujuk state lokal.

## Pengingat

`Reminders` (`memory/reminders.hpp`, header-only) menyimpan pengingat di tabel `reminders` pada file `memory_db` yang sama dengan `Memory`, tapi lewat **koneksi SQLite dan mutex sendiri**. Alasannya, tiga thread menyentuh database: thread kerja (tool), thread UI, dan `ticker`. Memisahkan koneksi menghindari satu koneksi dipakai bersamaan, dan `Memory` tidak berubah (hanya diberi waktu tunggu 2 detik agar dua koneksi tidak saling menolak). Waktu disimpan sebagai detik epoch.

- Tool (`tools/builtin/system/reminder_tools.hpp`) hanya membuat, melihat, dan membatalkan. `set_reminder` berisiko Write, dan waktu jatuh tempo hasil hitungan ditampilkan di prompt izin.
- `take_due(now)` mengambil yang jatuh tempo dan menandainya sudah berbunyi di bawah mutex, jadi satu pengingat tidak berbunyi dua kali di dalam satu proses.
- Pemeriksa ada di UI, bukan di inti: `ticker` TUI memeriksa sekitar tiap 1 detik dan menaruh baris `info`; CLI memeriksa sebelum tiap prompt. Tidak ada pemanggilan model.
- Mode Telegram mendaftarkan tool tanpa pembunyi, dengan catatan di deskripsi dan hasil `set_reminder` agar model tidak menjanjikan notifikasi.
- Jam sekarang disisipkan di system prompt tiap giliran (`now_line` di `chat_session.cpp`), sehingga model bisa menghitung "besok jam 9" tanpa memanggil `get_time`.



## Lapisan platform

`platform/` menampung kode yang berbeda antar-OS, supaya sisa kode tidak memakai API POSIX atau Win32 secara langsung. Pola tiap bagian sama: satu header pemilih (`#ifdef _WIN32`) yang memuat `*_posix.hpp` atau `*_win.hpp`. Pemanggil hanya meng-include header pemilih.

- `local_time.hpp`: `local_time(time_t)` dan `utc_time(time_t)` mengembalikan `std::tm` yang aman antar-thread (`localtime_r`/`gmtime_r` di POSIX, `localtime_s`/`gmtime_s` di Windows).
- `process.hpp`: `spawn_detached`, `program_exists`, `run_and_wait`, `run_capture`, dan `CaptureResult`. Semuanya berbasis argv (`std::vector<std::string>`), tanpa shell. Windows memakai `CreateProcessW`; argv digabung dengan aturan quoting `CommandLineToArgvW` di dalam `process_win.hpp`, dan folder kerja tidak dicari lebih dulu untuk `.exe`.
- `sysinfo.hpp`: data mentah info sistem (`sysinfo::Memory`, `Load`, `Disk`, `Battery`, `Uptime`). Tool `system_info` hanya memvalidasi dan memformat. Windows tidak punya load average, jadi baris CPU menampilkan "beban tidak terbaca".
- `terminal.hpp`: `stdin_is_tty()`, `stdout_is_tty()`, `install_sigint_handler()`, `init_terminal()`. Linux memakai `sigaction` tanpa `SA_RESTART`. Windows mengaktifkan konsol UTF-8 dan mode VT, dan memakai `std::signal`.
- `null_device.hpp`: `kNullDevice` (`/dev/null` atau `NUL`).
- `app_control.hpp`: `close_app` dan `open_url` per OS. Linux: `pkill`/`pgrep` dan `xdg-open`. Windows: `taskkill` (tanpa `/F`, `.exe` ditambahkan otomatis; Steam memakai `-shutdown`, Explorer ditolak) dengan verifikasi lewat daftar proses, dan `ShellExecuteW`.
- `totp_code.hpp`: `totp_code(secret, waktu)`. Linux memanggil `oathtool`. Windows memakai HMAC-SHA1 dari BCrypt bawaan Windows, dengan decode base32 dan pemotongan 6 digit yang ditulis sendiri.
- `path_rules.hpp`: aturan path tambahan untuk `PathGuard`. Windows menolak nama perangkat (`CON`, `NUL`, `COM1`, dan sebagainya), alternate data stream, path UNC, serta titik atau spasi di ujung nama, dan membandingkan komponen tanpa peka huruf besar-kecil. Linux tidak menambah aturan.

Kode khusus OS baru ditaruh di sini, bukan di tool atau `main.cpp`. Tool Hyprland hanya terdaftar bila `HYPRLAND_INSTANCE_SIGNATURE` ada, jadi otomatis tidak aktif di Windows. Cara membangun di Windows ada di `docs/windows.md`.