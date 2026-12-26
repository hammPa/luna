# Untuk pengembang: build Release lalu buat dist\luna-windows-x86_64.zip
param(
    [string]$CurlDir  = "D:\Project\libs\curl",
    [string]$MingwBin = "C:\mingw64\bin"
)
$ErrorActionPreference = "Stop"

$repo  = $PSScriptRoot
$build = Join-Path $repo "build-release"
$out   = Join-Path $repo "dist\luna-windows-x86_64"

cmake -S $repo -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$($CurlDir -replace '\\','/')"
if ($LASTEXITCODE -ne 0) { throw "cmake gagal" }
cmake --build $build --target luna
if ($LASTEXITCODE -ne 0) { throw "build gagal" }

if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory -Force $out | Out-Null

Copy-Item (Join-Path $build "luna.exe") $out
& (Join-Path $MingwBin "strip.exe") (Join-Path $out "luna.exe")
Copy-Item (Join-Path $CurlDir "bin\*.dll") $out
foreach ($dll in "libstdc++-6.dll", "libgcc_s_seh-1.dll", "libwinpthread-1.dll") {
    Copy-Item (Join-Path $MingwBin $dll) $out
}
$ca = Join-Path $CurlDir "bin\curl-ca-bundle.crt"
if (Test-Path $ca) { Copy-Item $ca $out }
Copy-Item (Join-Path $repo "config.example.json") $out

Compress-Archive -Path "$out\*" -DestinationPath "$out.zip" -Force
Write-Host "Jadi: $out.zip"