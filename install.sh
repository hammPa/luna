#!/usr/bin/env bash
# Untuk user: unduh rilis terbaru lalu pasang. Tidak butuh sudo atau compiler.
set -euo pipefail

main() {
    local base="${LUNA_BASE_URL:-https://github.com/hammPa/luna/releases/latest/download}"
    local name="luna-linux-x86_64"
    local bin_dir="$HOME/.luna/bin"
    local config_dir="${XDG_CONFIG_HOME:-$HOME/.config}/luna"

    if [ "$(uname -s)-$(uname -m)" != "Linux-x86_64" ]; then
        echo "Hanya tersedia untuk Linux x86_64." >&2
        return 1
    fi

    tmp="$(mktemp -d)"
    trap 'rm -rf "$tmp"' EXIT

    echo "Mengunduh $name..."
    curl -fsSL "$base/$name.tar.gz" -o "$tmp/$name.tar.gz"
    tar -C "$tmp" -xzf "$tmp/$name.tar.gz"

    mkdir -p "$bin_dir" "$config_dir"
    install -m 755 "$tmp/$name/luna" "$bin_dir/luna"

    # Config yang sudah ada tidak pernah ditimpa.
    if [ ! -e "$config_dir/config.json" ]; then
        install -m 600 "$tmp/$name/config.example.json" "$config_dir/config.json"
        echo "Isi dulu: $config_dir/config.json"
    fi

    echo "Terpasang: $bin_dir/luna"
    case ":$PATH:" in
        *":$bin_dir:"*) ;;
        *) echo "Tambahkan ke ~/.zshrc atau ~/.bashrc:  export PATH=\"$bin_dir:\$PATH\"" ;;
    esac
}

# Dipanggil di baris terakhir: unduhan yang terpotong tidak menjalankan apa pun.
main "$@"