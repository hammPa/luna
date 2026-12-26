# Luna

Asisten AI pribadi berbasis C++17 yang berjalan di terminal Linux dengan antarmuka TUI. Luna bisa ngobrol, mengingat hal tentangmu, menjalankan tool (file, aplikasi, URL, workspace dan jendela desktop, kirim file), dan bisa dikendalikan dari HP lewat bot Telegram, dengan sistem izin berlapis supaya aksi berbahaya tidak jalan sembarangan.

**Versi saat ini: 1.6.8**

[Riwayat versi](CHANGELOG.md)

## Fitur

- **Antarmuka TUI** (FTXUI): layar chat satu halaman, kotak izin interaktif, indikator saat menunggu jawaban. Mode `--cli` tetap tersedia untuk SSH dan pipe.
- **Backend AI agnostik**: semua provider yang kompatibel dengan OpenAI API (OpenAI, Mistral, Groq, DeepSeek, OpenRouter, router seperti 9router) dan model lokal lewat Ollama. Banyak provider dan model didaftarkan di `config.json`; ganti dengan mengubah `active`, tanpa rebuild.
- **Memori jangka panjang** (SQLite): riwayat chat dan fakta permanen tentangmu.
- **Tool calling**: model memanggil tool yang kamu daftarkan.
- **Permission gate**: setiap tool punya tingkat risiko; yang berisiko ditanyakan dulu.
- **Hidup/matikan tool**: `/tools` dan `/tool on|off nama` di TUI dan CLI. Tool yang dimatikan tidak dikirim ke model, jadi hemat token.
- **Profil tool**: kumpulan tool aktif yang diberi nama di `config.json` (mis. `file`, `jendela`), diganti dengan `/profile nama`. Hemat token karena hanya tool yang perlu yang dikirim ke model.
- **Ganti model saat berjalan**: `/model` menampilkan semua pasangan provider dan model di config, `/model nomor` berpindah tanpa restart. Riwayat tetap dipakai; jika gagal (mis. API key belum di-export), model lama tetap aktif.
- **Kontrol desktop Hyprland**: pindah workspace, lihat jendela yang terbuka, pindah fokus, dan tutup satu jendela atau seluruh aplikasi.
- **Mode Telegram**: kendalikan Luna dari HP dengan allowlist user, persetujuan y/n, dan kode TOTP untuk aksi berbahaya. Mendukung reverse proxy.
- **Cuaca dan pencarian web**: `weather` (tanpa API key) dan `search_web` lewat provider yang bisa diganti. Hasil web ditandai sebagai data tak tepercaya.
- **Log ke file**: riwayat aktivitas (panggilan LLM, aksi tool, aktivitas Telegram) tersimpan sebagai metadata, tanpa isi pesan.
- Indikator konteks: seberapa penuh percakapan terhadap `max_context`, di header TUI dan setelah tiap balasan di CLI
- **Render markdown**: tebal, miring, kode, daftar, judul, dan blok kode berbahasa di TUI, CLI, dan Telegram; tombol batal giliran dan /copy.
- **Kalkulator dan info sistem**: `calculator` dan `system_info` (memori, CPU, disk, baterai, uptime), keduanya Safe dan tanpa program luar.
- **Tool file lengkap**: selain baca, buat, ubah, dan hapus, kini ada `create_dir`, `append_file`, dan `move_file` (tidak menimpa), semuanya dibatasi workspace dan sistem izin.
- **Retry rate limit**: request yang kena rate limit (429) dicoba ulang otomatis (maks 2 kali, tunggu sampai 20 detik). Di TUI dan CLI ada indikator "coba ulang N/2 dalam X dtk", dan Esc / Ctrl+C tetap bisa membatalkan. Byte UTF-8 rusak tidak lagi menggagalkan giliran.
- **Aktivitas tool di layar**: selama tool berjalan, baris `luna` menampilkan "menjalankan nama_tool...". Setelah selesai, satu baris `info` mencatat hasilnya (`✓ nama · N ms`, `✗ nama · gagal`, atau `✗ nama · ditolak`) di TUI dan CLI.
- **Cari isi file**: `grep_files` mencari teks di dalam isi file workspace dan subfolder (teks biasa, bukan regex). Hanya membaca, dan melewati file biner, symlink, serta file rahasia.
- **Pengingat**: `set_reminder`, `list_reminders`, `cancel_reminder`. Saat jatuh tempo, teksnya tampil di layar TUI dan CLI tanpa memanggil model. Dari Telegram, pengingat bisa dibuat, dilihat, dan dibatalkan, tapi tidak dikirim ke Telegram. Hanya berbunyi selagi Luna terbuka.
- **Doctor**: `luna doctor` membuka menu untuk mengecek API key yang sudah atau belum diset (nilainya tidak dicetak), mencari dan menambah aplikasi ke `apps`, dan menggulir daftar aplikasi yang belum ditambahkan.
- **File rahasia terlindungi**: `read_file`, `move_file`, dan `delete_file` menolak file seperti `.env`, `*.key`, `*.db`, dan `config.json`.

## Instal

Tidak perlu compiler. Untuk x86_64.

**Linux** (butuh `curl` dan libcurl):

```bash
curl -fsSL https://raw.githubusercontent.com/hammPa/luna/main/install.sh | bash
```

**Windows** (PowerShell):

```powershell
irm https://raw.githubusercontent.com/hammPa/luna/main/install.ps1 | iex
```

Setelah itu isi config, lalu set API key (atau pakai Ollama):

| | Linux | Windows |
|---|---|---|
| Program | `~/.luna/bin/luna` | `%LOCALAPPDATA%\Programs\Luna\luna.exe` |
| Config | `~/.config/luna/config.json` | `%APPDATA%\luna\config.json` |

Buka terminal baru, lalu jalankan `luna`. Di Linux, tambahkan `~/.luna/bin` ke PATH kalau diminta installer.
Untuk memperbarui, jalankan perintah instal lagi; config tidak ditimpa.

**Menghapus** (config dan data tidak ikut dihapus):

```bash
curl -fsSL https://raw.githubusercontent.com/hammPa/luna/main/uninstall.sh | bash
```

```powershell
irm https://raw.githubusercontent.com/hammPa/luna/main/uninstall.ps1 | iex
```

Bagian di bawah ini untuk yang ingin membangun sendiri.

## Prasyarat

Sistem: **Linux** (utama) atau **Windows** dengan MinGW-w64, lihat [docs/windows.md](docs/windows.md). Tabel di bawah untuk Linux.

| Kebutuhan | Keterangan |
|---|---|
| Compiler C++17 | `g++` 9+ atau `clang++` |
| CMake | 3.15 atau lebih baru |
| libcurl (dev) | `sudo apt install libcurl4-openssl-dev` |
| nlohmann/json | satu file header di `third_party/nlohmann/json.hpp` |
| SQLiteCpp | di `third_party/SQLiteCpp` |
| FTXUI v6.1.9 | di `third_party/FTXUI` (di-vendor, tidak perlu dipasang sistem) |

Program pendukung (opsional; tool terkait hanya aktif jika programnya ada):

| Program | Untuk |
|---|---|
| `xdg-open` | `open_url` |
| `pkill`, `pgrep` (paket `procps`) | `close_app` |
| `hyprctl` | `switch_workspace`, `list_windows`, `focus_window`, `close_window` (hanya di dalam sesi Hyprland) |
| `oathtool` | TOTP (`sudo apt install oathtool`) |

Opsional: akun penyedia pencarian (saat ini Tavily) agar `search_web` aktif. `weather` tidak butuh akun.

## Spesifikasi minimal

| | |
|---|---|
| OS | Linux, atau Windows (diuji di Windows 11) |
| RAM untuk Luna | sekitar 15 MB (diukur di Linux), di luar model |
| Model cloud | koneksi internet |
| Model lokal 3-4B (Ollama) | disarankan RAM 8 GB |

## Build

```bash
git clone https://github.com/hammPa/luna
cd luna

# dependensi di third_party
mkdir -p third_party/nlohmann
# letakkan json.hpp dari rilis nlohmann/json di third_party/nlohmann/json.hpp
git clone https://github.com/SRombauts/SQLiteCpp.git third_party/SQLiteCpp

git clone --depth 1 --branch v6.1.9 https://github.com/ArthurSonzogni/FTXUI.git third_party/FTXUI

cp config.example.json ~/.config/luna/config.json   # lalu sesuaikan

mkdir build && cd build
cmake ..
make
```

Binary: `build/luna`. Peringatan kompiler penuh aktif (`-Wall -Wextra -Wpedantic`); target kualitas: build tanpa warning.

## Menjalankan

Dari folder `build/`:

```bash
./luna                # TUI (bawaan)
./luna --cli          # CLI (SSH atau pipe)
./luna --telegram     # bot Telegram
./luna doctor         # cek API key dan tambah aplikasi
./luna --help         # bantuan (juga -h)
```

Tanpa path, config dibaca dari `~/.config/luna/config.json` (Windows: `%APPDATA%\luna\config.json`).
Path lain tetap bisa ditulis sebagai argumen pertama (`./luna /path/config.json --cli`),
atau setelah `doctor` (`./luna doctor /path/config.json`).

TUI butuh terminal interaktif; untuk pipe pakai `--cli`, mis. `echo "halo" | ./luna --cli`.

## Dokumentasi

- [Konfigurasi](docs/config.md) dan [Ollama (model lokal)](docs/ollama.md)
- [TUI dan indikator konteks](docs/tui.md)
- [Tool, sistem izin, pencarian web](docs/tools.md)
- [Telegram dan TOTP](docs/telegram.md)
- [Log](docs/log.md)
- [Arsitektur dan cara menambah tool/backend](docs/architecture.md)
- [Keamanan, privasi, keterbatasan](docs/security.md)
- [Troubleshooting](docs/troubleshooting.md)
- [Windows](docs/windows.md).

## Roadmap

- [x] `delete_file` (ke `.trash/`), `/clear`
- [x] `switch_workspace` (Hyprland)
- [x] Base URL Telegram yang bisa diatur
- [x] Kontrol jendela: `list_windows`, `focus_window`, `close_window`
- [x] `search_files` dan `send_file` (kirim file ke Telegram)
- [x] `HttpClient::get`, lalu `search_web` dan `weather`
- [x] Backend lokal (Ollama)
- [x] Log ke file
- [x] Antarmuka TUI (FTXUI), CLI tetap tersedia lewat `--cli`
- [x] TUI: gulir riwayat, markdown, blok kode, tombol batal, `/copy`
- [x] Hidup/matikan tool saat berjalan
- [x] Profil tool (kumpulan tool aktif yang bisa diganti)
- [x] TUI: riwayat input (panah atas/bawah)
- [x] Config `providers` dengan banyak model
- [x] Ganti model saat berjalan (`/model`)
- [x] `calculator` dan `system_info`
- [x] `create_dir`, `append_file`, `move_file`
- [x] Retry otomatis rate limit (429) dengan indikator, tahan UTF-8 rusak
- [x] TUI dan CLI: aktivitas tool di layar
- [x] `grep_files` (cari isi file)
- [x] Pengingat (tampil di TUI dan CLI; Telegram hanya mengelola)
- [x] Windows (MinGW-w64)
- [x] `doctor` (cek API key dan wizard tambah aplikasi)
- [ ] Tool tambahan: kontrol volume dan media
- [ ] `fetch_url` (baca isi halaman, dengan pengaman SSRF)
- [ ] TUI: seleksi mouse otomatis.
- [ ] Streaming balasan
- [ ] `open_url` dengan pilihan browser dan jendela baru
- [ ] Tes otomatis (target CMake) dan CI
- [ ] Service systemd dan tugas terjadwal
- [ ] Sudo dengan allowlist perintah
- [ ] Voice note Telegram dan input suara (STT/TTS di luar inti Luna)