# Menjalankan Luna di Windows

Luna dibangun di Windows dengan MinGW-w64 (GCC), tanpa vcpkg dan tanpa Visual Studio. Binary hasilnya (`luna.exe`) jalan di `cmd` dan PowerShell.

## Yang dibutuhkan

| Alat | Catatan |
|---|---|
| MinGW-w64 (GCC 14.2, UCRT, thread POSIX) | Dari winlibs.com, mis. di `C:\mingw64`. Folder `bin`-nya ada di PATH |
| CMake 3.15+ dan Ninja | CMake dari cmake.org; Ninja ikut paket winlibs |
| libcurl untuk MinGW | Paket "win64-mingw" dari curl.se/windows, diekstrak ke `D:\Project\libs\curl` (harus ada `include\curl\curl.h`, `lib\`, dan `bin\`) |
| `third_party\` | FTXUI v6.1.9 (jangan 7.x), SQLiteCpp 3.3.2, dan `nlohmann\json.hpp` 3.11.3. Folder ini tidak masuk git; salin dari mesin Linux atau unduh manual |

Cek alat dasar:

```
g++ --version
cmake --version
ninja --version
```

## Membangun

Di PowerShell, dari folder repo:

```
mkdir build-win
cd build-win
cmake -G Ninja -DCMAKE_PREFIX_PATH=D:/Project/libs/curl ..
ninja
```

- Pakai `/` (bukan `\`) di path CMake.
- Kalau `find_package(CURL)` gagal, tunjuk manual: `-DCURL_INCLUDE_DIR=D:/Project/libs/curl/include -DCURL_LIBRARY=D:/Project/libs/curl/lib/libcurl.dll.a`.
- Kalau konfigurasi pernah gagal, kosongkan isi `build-win` lalu ulangi `cmake`.
- Peringatan `CMP0115` soal `run_cli` aman diabaikan.
- Build ulang setelah mengubah kode cukup `ninja` di folder `build-win`.

## Tes

Unduh `doctest.h` (lihat [testing.md](testing.md)), lalu di folder build:

```
cmake -DLUNA_BUILD_TESTS=ON ..
ninja
.\tests\luna_tests.exe
```

## Menjalankan

`luna.exe` butuh DLL curl dan runtime MinGW. Tambahkan ke PATH untuk sesi PowerShell yang sedang terbuka:

```
$env:PATH = "D:\Project\libs\curl\bin;C:\mingw64\bin;" + $env:PATH
.\luna.exe
.\luna.exe --cli
.\luna.exe --telegram
```

PATH ini hanya berlaku di jendela itu. Alternatifnya, salin `libcurl-x64.dll` (dan DLL lain yang diminta) ke folder `luna.exe`.

Mode TUI butuh terminal sungguhan (Windows Terminal disarankan). Windows 10 versi 1809 ke atas diperkirakan perlu untuk warna ANSI; belum diuji di versi lain.

Variabel lingkungan (PowerShell, hanya sesi ini): `$env:NINE_ROUTER_API_KEY="..."`, `$env:LUNA_ASSISTANT_BOT_TOKEN="..."`, `$env:LUNA_TOTP_SECRET="..."`. Permanen: `.\luna.exe doctor`, menu **API key dan secret**, lalu buka terminal baru.

## Config di Windows

- Config default: `%APPDATA%\luna\config.json`. Database dan log default: `%LOCALAPPDATA%\luna\`. Path lain bisa ditulis sebagai argumen: `.\luna.exe D:\path\config.json`.
- Path ditulis dengan `/`: `"allowed_dirs": ["D:/Project/Luna/workspace"]`. `memory_db` dan `log_file` boleh dikosongkan.
- `apps`: `run` berisi nama program (mis. `notepad`). `process` boleh ditulis tanpa `.exe`; kosongkan agar tidak bisa ditutup. `run` yang berspasi harus path absolut.
- Tool Hyprland tidak terdaftar di Windows.

## Doctor

```
.\luna.exe doctor
```

Pilih menu dengan panah dan Enter, Esc untuk kembali. Daftar aplikasi diambil dari Start Menu. Aplikasi Microsoft Store, pintasan yang membawa argumen, dan uninstaller tidak ditampilkan. Penyaringan uninstaller berdasarkan nama, jadi tetap baca konfirmasi sebelum menyimpan.

## Uninstall

```powershell
irm https://raw.githubusercontent.com/hammPa/luna/main/uninstall.ps1 | iex
```

Program dan entri PATH dihapus. Config dan data tetap ada. Tutup Luna dulu.

## Yang berbeda dari Linux

- `system_info`: beban CPU tidak tersedia.
- `PathGuard` menolak nama perangkat Windows (`CON`, `NUL`, dan sebagainya), `:` selain huruf drive, path `\\...`, serta nama berakhiran titik atau spasi.
- TOTP memakai BCrypt bawaan Windows, bukan `oathtool`.
- Satu bot Telegram hanya boleh dipakai satu instance Luna (dua instance dengan token sama gagal dengan error 409).

## Belum teruji atau belum didukung

- Nama file non-ASCII di path (uji dengan nama ASCII dulu).
- Junction dan nama pendek 8.3.
- Ctrl+C di mode Telegram.
- Terminal `cmd` lama (tanpa Windows Terminal) untuk TUI dan `/copy` (OSC 52).
- Build dengan MSVC.