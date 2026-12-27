# Tes

Tes otomatis memakai [doctest](https://github.com/doctest/doctest) 2.4.12 dan tidak ikut dibangun secara bawaan.

## Menyiapkan

`third_party/` tidak masuk git, jadi unduh sekali per mesin.

Linux:

```bash
mkdir -p third_party/doctest
curl -sSfL -o third_party/doctest/doctest.h https://raw.githubusercontent.com/doctest/doctest/v2.4.12/doctest/doctest.h
```

Windows:

```powershell
mkdir third_party\doctest
Invoke-WebRequest https://raw.githubusercontent.com/doctest/doctest/v2.4.12/doctest/doctest.h -OutFile third_party\doctest\doctest.h
```

## Menjalankan

Dari folder build:

```bash
cmake -DLUNA_BUILD_TESTS=ON ..
make            # atau ninja
./tests/luna_tests
```

Baris `ERROR` dan `WARN` yang tercetak berasal dari tes yang sengaja memicu kegagalan. Lihat baris `Status` di akhir. Untuk satu tes saja: `./tests/luna_tests -tc="Memory*"`.

## Cakupan

| File | Isi |
|---|---|
| `test_path.cpp` | `PathGuard` dan daftar file rahasia |
| `test_memory.cpp` | sesi, riwayat, fakta, migrasi |
| `test_parser.cpp` | parsing tool call |
| `test_apps.cpp` | validasi `open_app` dan `close_app`, penyimpanan config oleh `doctor` |
| `test_session.cpp` | `ChatSession` dengan model tiruan |
| `test_tools.cpp` | izin, registry, profil, kalkulator |
| `test_files.cpp` | tool file |
| `test_config.cpp` | pemuatan config |
| `test_commands.cpp` | perintah `/` |
| `test_misc.cpp` | TOTP, pengingat, format OpenAI dan Telegram, URL, aturan path Windows |
| `test_secrets.cpp` | penulisan `export` di file rc dan pembersihan input secret |