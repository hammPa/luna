# Untuk user: hapus program Luna. Config dan data TIDAK dihapus.
& {
    $ErrorActionPreference = "Stop"
    $dest    = Join-Path $env:LOCALAPPDATA "Programs\Luna"
    $confDir = Join-Path $env:APPDATA "luna"
    $dataDir = Join-Path $env:LOCALAPPDATA "luna"
    $exe     = Join-Path $dest "luna.exe"

    if (Get-Process luna -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe }) {
        Write-Host "Luna masih berjalan. Tutup dulu, lalu ulangi."
        return
    }

    if (Test-Path $dest) {
        Remove-Item $dest -Recurse -Force
        Write-Host "Dihapus: $dest"
    } else {
        Write-Host "Luna tidak ditemukan di $dest"
    }

    $userPath = [Environment]::GetEnvironmentVariable("Path", "User")
    $parts = $userPath -split ";"
    if ($parts -contains $dest) {
        $new = ($parts | Where-Object { $_ -and $_ -ne $dest }) -join ";"
        [Environment]::SetEnvironmentVariable("Path", $new, "User")
        Write-Host "PATH diperbarui."
    }

    Write-Host ""
    Write-Host "Config dan data tetap ada. Hapus sendiri kalau mau:"
    Write-Host "  $confDir"
    Write-Host "  $dataDir"
}