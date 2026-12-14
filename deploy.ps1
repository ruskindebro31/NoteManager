# deploy.ps1 — сборка дистрибутива NoteKeeper для Windows
#
# Использование:
#   .\deploy.ps1 -QtDir "C:\Qt\6.5.3\msvc2022_64"
#
# Что делает:
#   1) копирует собранный NoteKeeper.exe в dist/NoteKeeper;
#   2) запускает windeployqt (DLL Qt + плагины);
#   3) копирует OpenSSL (libcrypto-3-x64.dll, libssl-3-x64.dll) —
#      они нужны Qt6Network.dll, но windeployqt их не копирует.

param(
    [string]$BuildDir = "build",
    [string]$OutDir = "dist\NoteKeeper",
    [string]$QtDir = ""
)

$ErrorActionPreference = "Stop"

# Если Qt не указан — пытаемся определить по qmake в PATH.
if (-not $QtDir) {
    $qmake = Get-Command qmake -ErrorAction SilentlyContinue
    if ($qmake) {
        $QtDir = Split-Path (Split-Path $qmake.Source -Parent) -Parent
    } else {
        throw "Укажите -QtDir, например: -QtDir 'C:\Qt\6.5.3\msvc2022_64'"
    }
}

$exe = Join-Path $BuildDir "Release\NoteKeeper.exe"
if (-not (Test-Path $exe)) {
    throw "Не найден $exe. Сначала соберите проект: cmake --build $BuildDir --config Release"
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
Copy-Item $exe (Join-Path $OutDir "NoteKeeper.exe") -Force

$windeployqt = Join-Path $QtDir "bin\windeployqt.exe"
if (-not (Test-Path $windeployqt)) {
    throw "Не найден windeployqt: $windeployqt"
}
& $windeployqt --release --no-translations (Join-Path $OutDir "NoteKeeper.exe")

# OpenSSL для Qt6Network (TLS/HTTPS). Без них приложение не запустится.
foreach ($dll in @("libcrypto-3-x64.dll", "libssl-3-x64.dll")) {
    $src = Join-Path $QtDir "bin\$dll"
    if (Test-Path $src) {
        Copy-Item $src $OutDir -Force
    } else {
        Write-Warning "Не найден $dll в $QtDir\bin — HTTPS/HTTP может не работать"
    }
}

Write-Host "Дистрибутив готов: $OutDir"
