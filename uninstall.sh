#!/usr/bin/env bash
# Untuk user: hapus program Luna. Config dan data TIDAK dihapus.
set -euo pipefail

main() {
    local bin_dir="$HOME/.luna/bin"
    local config_dir="${XDG_CONFIG_HOME:-$HOME/.config}/luna"
    local data_dir="${XDG_DATA_HOME:-$HOME/.local/share}/luna"

    if [ -e "$bin_dir/luna" ]; then
        rm -f "$bin_dir/luna"
        echo "Dihapus: $bin_dir/luna"
    else
        echo "Luna tidak ditemukan di $bin_dir"
    fi
    # Hanya folder kosong yang ikut dihapus.
    rmdir "$bin_dir" "$HOME/.luna" 2>/dev/null || true

    echo
    echo "Config dan data tetap ada. Hapus sendiri kalau mau:"
    echo "  $config_dir"
    echo "  $data_dir"
    echo "Kalau dulu menambahkan $bin_dir ke PATH, hapus barisnya di ~/.zshrc atau ~/.bashrc."
}

# Dipanggil di baris terakhir: unduhan yang terpotong tidak menjalankan apa pun.
main "$@"