# Untuk user: unduh rilis terbaru lalu pasang. Tidak butuh admin atau compiler.
& {
    $ErrorActionPreference = "Stop"
    $ProgressPreference = "SilentlyContinue"   # unduhan jauh lebih cepat

    $url     = "https://github.com/hammPa/luna/releases/latest/download/luna-windows-x86_64.zip"
    $dest    = Join-Path $env:LOCALAPPDATA "Programs\Luna"
    $confDir = Join-Path $env:APPDATA "luna"
    $tmp     = Join-Path $env:TEMP ("luna-" + [guid]::NewGuid())
    New-Item -ItemType Directory $tmp | Out-Null
    try {
        Write-Host "Mengunduh Luna..."
        Invoke-WebRequest $url -OutFile "$tmp\luna.zip" -UseBasicParsing
        Expand-Archive "$tmp\luna.zip" "$tmp\app"

        New-Item -ItemType Directory -Force $dest, $confDir | Out-Null
        foreach ($pattern in "luna.exe", "*.dll", "*.crt") {
            Copy-Item "$tmp\app\$pattern" $dest -Force
        }

        # Config yang sudah ada tidak pernah ditimpa.
        $config = Join-Path $confDir "config.json"
        if (-not (Test-Path $config)) {
            Copy-Item "$tmp\app\config.example.json" $config
            Write-Host "Isi dulu: $config"
        }

        $userPath = [Environment]::GetEnvironmentVariable("Path", "User")
        if (($userPath -split ";") -notcontains $dest) {
            $new = (@($userPath, $dest) | Where-Object { $_ }) -join ";"
            [Environment]::SetEnvironmentVariable("Path", $new, "User")
            Write-Host "PATH diperbarui. Buka terminal baru."
        }
        Write-Host "Terpasang: $dest\luna.exe"
    } finally {
        Remove-Item $tmp -Recurse -Force
    }
}