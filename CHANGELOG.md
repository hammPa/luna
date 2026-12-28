# Riwayat versi

## 1.6.10
Daftar pilihan di TUI, pengisian secret dari `doctor`, tes otomatis (doctest, opsi `LUNA_BUILD_TESTS`), dan perbaikan bug:

- TUI: `/model` dan `/profile` membuka daftar pilihan (panah dan Enter). `/model nomor` dan `/profile nama` tetap berfungsi.
- TUI: `/tools` membuka daftar tool; `Space` menghidupkan atau mematikan. `/tool on|off nama` tetap berfungsi.
- Linux: `close_app` juga menutup aplikasi yang nama prosesnya berakhiran `.py`, `.sh`, atau `-bin`, dan pesannya lebih jelas kalau proses tidak ditemukan.
- `doctor`: API key dan secret bisa diisi, diubah, dan dihapus (ketikan tersembunyi). Linux menulis ke `~/.zshrc` atau `~/.bashrc`, Windows ke environment variable user.
- TUI: keempat daftar pilihan memakai satu komponen dengan tampilan baru.
- Windows: `run` berisi path absolut berspasi tidak lagi membuat Luna gagal start.
- Windows: `close_app` memverifikasi aplikasinya benar-benar tertutup, menutup Steam lewat `-shutdown`, dan tidak pernah menutup Explorer.
- Windows: `doctor` bisa menyimpan config berkali-kali (sebelumnya gagal karena `.bak` sudah ada).
- Windows: `doctor` tidak lagi menawarkan uninstaller.
- `close_app`: model diingatkan untuk tidak menutup aplikasi lain sebagai pengganti.
- Tool call dengan `id` atau `name` bertipe salah dari provider tidak lagi menyebabkan error.

## 1.6.9
Sesi percakapan (`/new`, `/session`, hapus sesi) di TUI, CLI, dan Telegram, serta tool `volume`.

## 1.6.8
Menu `doctor` yang bisa dipilih, `--help`, skrip uninstall, dan perlindungan file rahasia di `read_file`, `move_file`, dan `delete_file`.

## 1.6.7
Paket siap pakai dan instalasi satu baris untuk Linux dan Windows.

## 1.6.6
Tool calling Gemini tidak lagi gagal dengan error 400 `thought_signature`.

## 1.6.5
Folder config dan data default, serta perbaikan jawaban kosong dan tool yang diulang.

## 1.6.4
Perintah `doctor` untuk memeriksa API key yang sudah diset dan menambah aplikasi ke config lewat wizard.

## 1.6.3
Windows: Luna dapat dibangun dengan MinGW-w64 dan dijalankan di CLI, TUI, dan Telegram. Lapisan platform/ kini mencakup proses (CreateProcessW), terminal, info sistem, kontrol aplikasi, TOTP (BCrypt), dan aturan path Windows. Perilaku di Linux tidak berubah.

## 1.6.2
Refactor: info sistem (sysinfo) dan terminal/sinyal (terminal) dipindah ke platform/ sebagai persiapan Windows. Tanpa perubahan perilaku di Linux.

## 1.6.1
Refactor: waktu lokal (local_time) dan urusan proses dipindah ke platform/ sebagai persiapan Windows; log "chat round" kini mencatat text_bytes. Tanpa perubahan perilaku di Linux.

## 1.6.0
Pengingat: set_reminder, list_reminders, cancel_reminder. Tampil di TUI dan CLI saat jatuh tempo tanpa memanggil model; dari Telegram hanya dikelola, tidak dikirim.

## 1.5.10
Tool baru grep_files: mencari teks di dalam isi file workspace.

## 1.5.9
Perapian: pesan error perintah terlihat di TUI, /help menyesuaikan antarmuka, include tidak terpakai dihapus, dan cacat docs diperbaiki.

## 1.5.8
Refactor: OpenAIBackend pindah ke llm/openai/ dan dipecah (openai_http, openai_format), run_cli pindah ke cli/. Tanpa perubahan perilaku.

## 1.5.7
Aktivitas tool tampil di layar: teks "menjalankan ..." saat berjalan dan satu baris hasil (berhasil, gagal, ditolak, dengan durasi) setelahnya, di TUI dan CLI.

## 1.5.6
Coba ulang otomatis saat kena rate limit (429) dengan indikator di layar, dan byte UTF-8 rusak tidak lagi menggagalkan giliran.

## 1.5.5
Tool file baru: `create_dir`, `append_file` (menambah di akhir file yang sudah ada), dan `move_file` (pindah atau ganti nama, tidak pernah menimpa)

## 1.5.4
Tool `calculator` (parser ekspresi sendiri, tanpa eval) dan `system_info` (memori, CPU, disk, baterai, uptime dari `/proc` dan `/sys`)

## 1.5.3
Refactor `load_config` tanpa perubahan perilaku: dipecah jadi header per bagian di `utils/config/` (apps, profiles, telegram, providers, search, misc, reject_old)

## 1.5.2
Refactor folder `tui/` tanpa perubahan perilaku: dipecah jadi subfolder `core/`, `render/`, `input/`; `tui_markdown.cpp` dipecah (`tui_utf8`, `tui_wrap`), `tui_events.cpp` dipecah (`input_history`, `copy_command`); tidak ada file di atas 200 baris

## 1.5.1
Ganti model saat berjalan: `/model` menampilkan daftar bernomor, `/model nomor` berpindah (TUI dan CLI); header TUI menampilkan provider dan model aktif secara langsung; semua provider dan model di config divalidasi saat start

## 1.5.0
Config memakai `providers` (banyak model per provider) dan `active`; `max_context` dan `history_limit` per model, `timeout_sec` per provider; field `backend`, `model`, `base_url`, `api_key_env`, `max_context`, `timeout_sec`, `history_limit` tingkat atas dihapus (perubahan yang memutus kompatibilitas)

## 1.4.2
TUI: riwayat input dengan panah atas/bawah; jumlahnya diatur lewat `input_history_max` di config (bawaan 100, 0 = mati)

## 1.4.1
Profil tool: `profiles` dan `active_profile` di config, `/profile` untuk melihat dan mengganti profil (TUI dan CLI); header TUI menampilkan jumlah tool aktif dan nama profil secara langsung

## 1.4.0
Hidup/matikan tool saat berjalan: `/tools` dan `/tool on|off nama` (TUI dan CLI); tool nonaktif tidak dikirim ke model sehingga hemat token

## 1.3.2
Refactor `main.cpp` tanpa perubahan perilaku: `Mode` dipakai di semua tempat, argumen dipisah ke `parse_mode()`, objek dikumpulkan di `struct App` dengan `start_app()`, mode CLI pindah ke `app/run_cli.cpp`, dan `register_*_tools` pindah ke `app/register_tools.cpp`

## 1.3.1
Gulir TUI kembali mulus per baris layar, blok kode dibungkus; daftar tool tidak lagi dikirim dua kali ke model (hemat sekitar 700-800 token per panggilan)

## 1.3.0
Render markdown di TUI, CLI, dan Telegram (tebal, miring, kode, daftar, judul, kutipan, tautan, blok kode berbahasa); tombol batal giliran (Esc di TUI, Ctrl+C di CLI); `/copy` dan `/copy code` di TUI

## 1.2
Indikator konteks (TUI/CLI), `/ctx`, modularisasi TUI

## 1.1
TUI: tema, gulir riwayat, menu perintah `/`; struktur `tools/builtin/` per kategori

## 1.0
Antarmuka TUI (FTXUI) menggantikan CLI sebagai mode bawaan; CLI tetap ada lewat `--cli`

## 0.9
Log ke file (rotasi, tanpa isi pesan) dan dokumentasi model lokal lewat Ollama

## 0.8
Akses web: `HttpClient::get`, `weather` (Open-Meteo), `search_web` dengan provider pencarian yang bisa diganti (`SearchProvider`, saat ini Tavily)

## 0.7
`search_files`, `send_file` (unggah file ke Telegram dengan persetujuan TOTP), tingkat risiko `Exfiltrate`, upload multipart

## 0.6
Kontrol jendela Hyprland (`list_windows`, `focus_window`, `close_window`), `close_app` melaporkan hasil sebenarnya

## 0.5
`delete_file` (ke `.trash`), `switch_workspace` (Hyprland), `/clear`, base URL Telegram yang bisa diatur (reverse proxy)

## 0.4
Mode Telegram, persetujuan dari HP, TOTP untuk aksi berbahaya

## 0.3
Tool calling, permission gate, tool file dan aplikasi

## 0.2
Memori SQLite (`messages`, `facts`)

## 0.1
Chat CLI, `HttpClient`, backend OpenAI-compatible, config