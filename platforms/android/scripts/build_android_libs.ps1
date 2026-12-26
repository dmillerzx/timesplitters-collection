<#
.SYNOPSIS
    Cross-compiles Android ARM64 (arm64-v8a) engine (libmain.so) and title
    libraries (libts2.so, libtsfp.so) using Android NDK + Ninja.
#>
[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))

# 1. Locate Android NDK
$androidSdk = @($env:ANDROID_HOME, $env:ANDROID_SDK_ROOT, "C:\Android\Sdk", (Join-Path $env:LOCALAPPDATA "Android\Sdk")) |
    Where-Object { -not [string]::IsNullOrWhiteSpace($_) -and (Test-Path $_) } |
    Select-Object -First 1
$ndkPath = $env:ANDROID_NDK_HOME
if (-not $ndkPath -and $androidSdk -and (Test-Path (Join-Path $androidSdk "ndk"))) {
    $ndkDir = Get-ChildItem (Join-Path $androidSdk "ndk") -Directory | Sort-Object Name -Descending | Select-Object -First 1
    if ($ndkDir) { $ndkPath = $ndkDir.FullName }
}
if (-not $ndkPath -or -not (Test-Path (Join-Path $ndkPath "build\cmake\android.toolchain.cmake"))) {
    throw "Android NDK not found. Set ANDROID_NDK_HOME or install NDK via Android SDK."
}
Write-Host "Using Android NDK: $ndkPath" -ForegroundColor Cyan

$ninja = (Get-Command ninja -ErrorAction SilentlyContinue).Source
if (-not $ninja) { throw "ninja not found on PATH." }

# 2. Ensure DXC headers (dxcapi.h) are available for XBOXRECOMP_VULKAN=ON
$dxcIncBase = Join-Path $repoRoot "build\android-deps\dxc\include"
$dxcHeaderDir = Join-Path $dxcIncBase "dxc"
if (-not (Test-Path (Join-Path $dxcHeaderDir "WinAdapter.h"))) {
    Write-Host "Fetching official Microsoft Linux DXC release headers (includes WinAdapter.h)..." -ForegroundColor Cyan
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $rel = Invoke-RestMethod -Uri "https://api.github.com/repos/microsoft/DirectXShaderCompiler/releases/latest" -Headers @{ "User-Agent" = "ts-collection-builder" }
    $asset = $rel.assets | Where-Object { $_.name -match "^linux_dxc_.*\.tar\.gz$" } | Select-Object -First 1
    if (-not $asset) { throw "Could not find linux_dxc_*.tar.gz in latest DirectXShaderCompiler release." }
    $tmp = Join-Path $repoRoot "build\_tmp_dxc"
    New-Item -ItemType Directory -Force -Path $tmp | Out-Null
    $tgz = Join-Path $tmp "dxc.tar.gz"
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $tgz -UseBasicParsing
    & tar -xzf $tgz -C $tmp
    if ($LASTEXITCODE -ne 0) { throw "tar extract failed for DXC" }
    $found = Get-ChildItem $tmp -Recurse -Filter "WinAdapter.h" | Select-Object -First 1
    if (-not $found) { throw "WinAdapter.h not found in Linux DXC release archive." }
    New-Item -ItemType Directory -Force -Path $dxcHeaderDir | Out-Null
    Copy-Item (Join-Path $found.Directory.FullName "*") $dxcHeaderDir -Recurse -Force
    Remove-Item $tmp -Recurse -Force
}
Write-Host "Using DXC headers: $dxcHeaderDir" -ForegroundColor Cyan

# 3. Cross-compile both titles
$toolchain = (Join-Path $ndkPath "build\cmake\android.toolchain.cmake") -replace "\\","/"
$adrenoToolsDir = Join-Path $repoRoot "platforms\android\third_party\adrenotools"
$ffmpegDir = Join-Path $repoRoot "build\android-deps\ffmpeg"
$ffmpegArg = @()
if (Test-Path (Join-Path $ffmpegDir "lib\libavcodec.a")) {
    Write-Host "Using static ARM64 FFmpeg (XMV): $ffmpegDir" -ForegroundColor Cyan
    $ffmpegArg = @("-DXBOXRECOMP_FFMPEG_DIR=$($ffmpegDir -replace '\\','/')")
} else {
    Write-Host "No static ARM64 FFmpeg at $ffmpegDir (run platforms/android/scripts/build_ffmpeg_arm64.sh in WSL for XMV playback)" -ForegroundColor Yellow
}
$outDir = Join-Path $repoRoot "build\android-arm64\out"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$titles = @(
    @{ Name = "ts2";  GenVar = "TS2_GEN_ROOT";  GenRoot = (Join-Path $repoRoot "build\ts2\recomp_root");  OutSo = "libts2.so";  CopyMain = $true },
    @{ Name = "tsfp"; GenVar = "TSFP_GEN_ROOT"; GenRoot = (Join-Path $repoRoot "build\tsfp\recomp_root"); OutSo = "libtsfp.so"; CopyMain = $false }
)

foreach ($t in $titles) {
    if (-not (Test-Path (Join-Path $t.GenRoot "recomp\gen"))) {
        throw "Lifted sources missing for $($t.Name) at $($t.GenRoot). Run scripts/build_$($t.Name).py first."
    }
    $srcDir = Join-Path $repoRoot "titles\$($t.Name)"
    $bldDir = Join-Path $repoRoot "build\android-arm64\$($t.Name)"
    Write-Host "`n=== Configuring & Building Android ARM64: $($t.Name) ===" -ForegroundColor Cyan
    cmake -S $srcDir -B $bldDir -G Ninja `
        "-DCMAKE_TOOLCHAIN_FILE=$toolchain" `
        "-DANDROID_ABI=arm64-v8a" `
        "-DANDROID_PLATFORM=android-30" `
        "-DCMAKE_BUILD_TYPE=Release" `
        "-DXBOXRECOMP_ANDROID_SPLIT=ON" `
        "-DXBOXRECOMP_DXC_INCLUDE=$($dxcHeaderDir -replace '\\','/')" `
        "-DXBOXRECOMP_ADRENOTOOLS_DIR=$($adrenoToolsDir -replace '\\','/')" `
        @ffmpegArg `
        "-D$($t.GenVar)=$($t.GenRoot -replace '\\','/')" `
        "-DCMAKE_SHARED_LINKER_FLAGS=-Wl,-z,max-page-size=16384"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    $targets = @("main", "game")
    if ($t.CopyMain -and (Test-Path (Join-Path $adrenoToolsDir "CMakeLists.txt"))) {
        $targets += @("hook_impl", "main_hook", "file_redirect_hook", "gsl_alloc_hook")
    }
    cmake --build $bldDir --target @targets --parallel
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    $gameSo = Get-ChildItem $bldDir -Recurse -Filter "libgame.so" | Select-Object -First 1
    if (-not $gameSo) { throw "libgame.so not found in $bldDir" }
    Copy-Item $gameSo.FullName (Join-Path $outDir $t.OutSo) -Force
    Write-Host "[OK] Built $($t.OutSo)" -ForegroundColor Green

    if ($t.CopyMain) {
        $mainSo = Get-ChildItem $bldDir -Recurse -Filter "libmain.so" | Select-Object -First 1
        if (-not $mainSo) { throw "libmain.so not found in $bldDir" }
        Copy-Item $mainSo.FullName (Join-Path $outDir "libmain.so") -Force
        Write-Host "[OK] Built libmain.so" -ForegroundColor Green
        foreach ($hookName in @("libhook_impl.so", "libmain_hook.so", "libfile_redirect_hook.so", "libgsl_alloc_hook.so")) {
            $hookSo = Get-ChildItem $bldDir -Recurse -Filter $hookName | Select-Object -First 1
            if ($hookSo) {
                Copy-Item $hookSo.FullName (Join-Path $outDir $hookName) -Force
                Write-Host "[OK] Built $hookName" -ForegroundColor Green
            }
        }
    }
}

# 4. Verify ELF headers & exported symbols
$llvmReadelf = Get-ChildItem (Join-Path $ndkPath "toolchains\llvm\prebuilt") -Recurse -Filter "llvm-readelf.exe" | Select-Object -First 1 -ExpandProperty FullName
$llvmNm = Get-ChildItem (Join-Path $ndkPath "toolchains\llvm\prebuilt") -Recurse -Filter "llvm-nm.exe" | Select-Object -First 1 -ExpandProperty FullName

foreach ($soName in @("libmain.so", "libts2.so", "libtsfp.so")) {
    $soPath = Join-Path $outDir $soName
    Write-Host "`n=== Verifying $soName ===" -ForegroundColor Cyan
    if ($llvmReadelf) {
        & $llvmReadelf -h $soPath | Select-String "Machine:|Class:" | ForEach-Object { "  $($_.Line.Trim())" }
    }
    if ($llvmNm -and $soName -ne "libmain.so") {
        & $llvmNm -D $soPath | Select-String "recomp_title_main|recomp_lookup$" | ForEach-Object { "  $($_.Line.Trim())" }
    }
}
exit 0
