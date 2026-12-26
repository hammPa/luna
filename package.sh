#!/usr/bin/env bash
# Untuk pengembang: build Release lalu buat dist/luna-linux-x86_64.tar.gz
set -euo pipefail

repo="$(cd "$(dirname "$0")" && pwd)"
build="$repo/build-release"
out="$repo/dist/luna-linux-x86_64"

cmake -S "$repo" -B "$build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --target luna --parallel "$(nproc)"

rm -rf "$out"
mkdir -p "$out"
cp "$build/luna" "$repo/config.example.json" "$out/"
strip "$out/luna"
tar -C "$repo/dist" -czf "$out.tar.gz" luna-linux-x86_64
echo "Jadi: $out.tar.gz"