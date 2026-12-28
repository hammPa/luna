# Fitur

## Antarmuka & Kontrol Percakapan

- **Antarmuka TUI** (FTXUI): layar chat satu halaman, kotak izin interaktif, indikator saat menunggu jawaban. Mode `--cli` tetap tersedia untuk SSH dan pipe.
- **Render markdown**: tebal, miring, kode, daftar, judul, dan blok kode berbahasa di TUI, CLI, dan Telegram; tombol batal giliran dan /copy.
- Indikator konteks: seberapa penuh percakapan terhadap `max_context`, di header TUI dan setelah tiap balasan di CLI
- **Sesi percakapan**: `/new` untuk obrolan baru, `/session` untuk membuka atau menghapus obrolan lama. Fakta dan pengingat berlaku di semua sesi.
- **Ganti model saat berjalan**: `/model` menampilkan semua pasangan provider dan model di config; di TUI dipilih dengan panah dan Enter, `/model nomor` juga bisa. Berpindah tanpa restart. Riwayat tetap dipakai; jika gagal (mis. API key belum di-export), model lama tetap aktif.

## Backend AI & Ketahanan

- **Backend AI agnostik**: semua provider yang kompatibel dengan OpenAI API (OpenAI, Mistral, Groq, DeepSeek, OpenRouter, router seperti 9router) dan model lokal lewat Ollama. Banyak provider dan model didaftarkan di `config.json`; ganti dengan mengubah `active`, tanpa rebuild.
- **Retry rate limit**: request yang kena rate limit (429) dicoba ulang otomatis (maks 2 kali, tunggu sampai 20 detik). Di TUI dan CLI ada indikator "coba ulang N/2 dalam X dtk", dan Esc / Ctrl+C tetap bisa membatalkan. Byte UTF-8 rusak tidak lagi menggagalkan giliran.

## Memori & Pengingat

- **Memori jangka panjang** (SQLite): riwayat chat dan fakta permanen tentangmu.
- **Pengingat**: `set_reminder`, `list_reminders`, `cancel_reminder`. Saat jatuh tempo, teksnya tampil di layar TUI dan CLI tanpa memanggil model. Dari Telegram, pengingat bisa dibuat, dilihat, dan dibatalkan, tapi tidak dikirim ke Telegram. Hanya berbunyi selagi Luna terbuka.

## Tool Calling & Keamanan

- **Tool calling**: model memanggil tool yang kamu daftarkan.
- **Permission gate**: setiap tool punya tingkat risiko; yang berisiko ditanyakan dulu.
- **Hidup/matikan tool**: `/tools` dan `/tool on|off nama` di TUI dan CLI. Tool yang dimatikan tidak dikirim ke model, jadi hemat token.
- **Profil tool**: kumpulan tool aktif yang diberi nama di `config.json` (mis. `file`, `jendela`), diganti dengan `/profile nama`. Hemat token karena hanya tool yang perlu yang dikirim ke model.
- **Aktivitas tool di layar**: selama tool berjalan, baris `luna` menampilkan "menjalankan nama_tool...". Setelah selesai, satu baris `info` mencatat hasilnya (`✓ nama · N ms`, `✗ nama · gagal`, atau `✗ nama · ditolak`) di TUI dan CLI.
- **File rahasia terlindungi**: `read_file`, `move_file`, dan `delete_file` menolak file seperti `.env`, `*.key`, `*.db`, dan `config.json`.

## Kumpulan Tool Bawaan

- **Tool file lengkap**: selain baca, buat, ubah, dan hapus, kini ada `create_dir`, `append_file`, dan `move_file` (tidak menimpa), semuanya dibatasi workspace dan sistem izin.
- **Cari isi file**: `grep_files` mencari teks di dalam isi file workspace dan subfolder (teks biasa, bukan regex). Hanya membaca, dan melewati file biner, symlink, serta file rahasia.
- **Kontrol desktop Hyprland**: pindah workspace, lihat jendela yang terbuka, pindah fokus, dan tutup satu jendela atau seluruh aplikasi.
- **Volume**: tool `volume` untuk melihat, mengatur, dan membisukan suara (Linux lewat `wpctl`, Windows lewat Core Audio).
- **Kalkulator dan info sistem**: `calculator` dan `system_info` (memori, CPU, disk, baterai, uptime), keduanya Safe dan tanpa program luar.
- **Cuaca dan pencarian web**: `weather` (tanpa API key) dan `search_web` lewat provider yang bisa diganti. Hasil web ditandai sebagai data tak tepercaya.

## Mode Telegram, Diagnostik & Log

- **Mode Telegram**: kendalikan Luna dari HP dengan allowlist user, persetujuan y/n, dan kode TOTP untuk aksi berbahaya. Mendukung reverse proxy.
- **Doctor**: `luna doctor` membuka menu untuk melihat, mengisi, mengubah, dan menghapus API key dan secret (nilainya tidak pernah dicetak), mencari dan menambah aplikasi ke `apps`, dan menggulir daftar aplikasi yang belum ditambahkan.
- **Log ke file**: riwayat aktivitas (panggilan LLM, aksi tool, aktivitas Telegram) tersimpan sebagai metadata, tanpa isi pesan.