<#
.SYNOPSIS
    Downloads BtbN FFmpeg Windows x64 LGPL shared build into external/DirectXbox-Recomp/third_party/ffmpeg
    and optionally copies runtime DLLs beside built executables.
#>
[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$ffDir = Join-Path $repoRoot "external\DirectXbox-Recomp\third_party\ffmpeg"
$incCheck = Join-Path $ffDir "include\libavcodec\avcodec.h"
$binDir = Join-Path $ffDir "bin"

if ((Test-Path $incCheck) -and (Get-ChildItem $binDir -Filter "avcodec-*.dll" -ErrorAction SilentlyContinue)) {
    Write-Host "[OK] FFmpeg already present at $ffDir" -ForegroundColor Green
} else {
    $url = "https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-lgpl-shared.zip"
    $tmpDir = Join-Path $repoRoot "build\_tmp_ffmpeg"
    $zipPath = Join-Path $tmpDir "ffmpeg.zip"
    New-Item -ItemType Directory -Force -Path $tmpDir | Out-Null

    Write-Host "Downloading BtbN FFmpeg LGPL shared build..." -ForegroundColor Cyan
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    Invoke-WebRequest -Uri $url -OutFile $zipPath -UseBasicParsing

    Write-Host "Extracting FFmpeg..." -ForegroundColor Cyan
    Expand-Archive -Path $zipPath -DestinationPath $tmpDir -Force
    $inner = Get-ChildItem $tmpDir -Directory | Where-Object { Test-Path (Join-Path $_.FullName "include\libavcodec\avcodec.h") } | Select-Object -First 1
    if (-not $inner) { throw "Could not locate include/libavcodec/avcodec.h inside downloaded archive." }

    New-Item -ItemType Directory -Force -Path $ffDir | Out-Null
    Copy-Item (Join-Path $inner.FullName "include") $ffDir -Recurse -Force
    Copy-Item (Join-Path $inner.FullName "bin") $ffDir -Recurse -Force
    Remove-Item $tmpDir -Recurse -Force
    Write-Host "[OK] Installed FFmpeg into $ffDir" -ForegroundColor Green
}

foreach ($relDir in @("build\tsfp\Release", "build\ts2\Release")) {
    $dst = Join-Path $repoRoot $relDir
    if (Test-Path $dst) {
        Get-ChildItem $binDir -Filter "*.dll" | Copy-Item -Destination $dst -Force
        Write-Host "[OK] Copied FFmpeg DLLs -> $relDir" -ForegroundColor Green
    }
}
exit 0
