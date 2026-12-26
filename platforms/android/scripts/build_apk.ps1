<#
.SYNOPSIS
    Packages a signed Android ARM64 APK (libmain.so + libdxcompiler.so) using make_apk.py.
#>
[CmdletBinding()]
param(
    [switch]$Profileable,
    [int]$VersionCode = 5,
    [string]$VersionName = "0.1.5-rp5"
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))

# 0. Ensure JAVA_HOME points to a valid JDK (e.g. if upgraded from .21 to .103)
if (-not $env:JAVA_HOME -or -not (Test-Path (Join-Path $env:JAVA_HOME "bin\java.exe"))) {
    $javacCmd = Get-Command javac -ErrorAction SilentlyContinue
    if ($javacCmd) {
        $env:JAVA_HOME = Split-Path -Parent (Split-Path -Parent $javacCmd.Source)
        Write-Host "Auto-detected JAVA_HOME: $env:JAVA_HOME" -ForegroundColor DarkGray
    }
}

# 1. Locate Android SDK & NDK
$androidSdk = @($env:ANDROID_HOME, $env:ANDROID_SDK_ROOT, "C:\Android\Sdk", (Join-Path $env:LOCALAPPDATA "Android\Sdk")) |
    Where-Object { -not [string]::IsNullOrWhiteSpace($_) -and (Test-Path (Join-Path $_ "platforms")) } |
    Select-Object -First 1
if (-not $androidSdk) { throw "Android SDK not found." }

$ndkPath = $env:ANDROID_NDK_HOME
if (-not $ndkPath -and (Test-Path (Join-Path $androidSdk "ndk"))) {
    $ndkDir = Get-ChildItem (Join-Path $androidSdk "ndk") -Directory | Sort-Object Name -Descending | Select-Object -First 1
    if ($ndkDir) { $ndkPath = $ndkDir.FullName }
}
if (-not $ndkPath) { throw "Android NDK not found." }

# 2. Ensure libmain.so exists
$outDir = Join-Path $repoRoot "build\android-arm64\out"
$mainSo = Join-Path $outDir "libmain.so"
if (-not (Test-Path $mainSo)) {
    & (Join-Path $PSScriptRoot "build_android_libs.ps1")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

# 3. Extract Android Bionic arm64 libdxcompiler.so from upstream GPL-3.0 split2-recomp APK
$dxcLibDir = Join-Path $repoRoot "build\android-deps\dxc\lib"
$dxcSo = Join-Path $dxcLibDir "libdxcompiler.so"
if (-not (Test-Path $dxcSo)) {
    Write-Host "Fetching Android Bionic arm64 libdxcompiler.so from split2-recomp v0.5.2..." -ForegroundColor Cyan
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $tmp = Join-Path $repoRoot "build\_tmp_dxc_apk"
    New-Item -ItemType Directory -Force -Path $tmp | Out-Null
    New-Item -ItemType Directory -Force -Path $dxcLibDir | Out-Null
    $apkZip = Join-Path $tmp "split2.zip"
    $legacyApk = Join-Path $tmp "split2.apk"
    if (Test-Path $legacyApk) {
        Move-Item -Path $legacyApk -Destination $apkZip -Force
    }
    $url = "https://github.com/phobos665/split2-recomp/releases/download/v0.5.2/split2-v0.5.2-android-arm64.apk"
    if (-not (Test-Path $apkZip)) {
        Invoke-WebRequest -Uri $url -OutFile $apkZip -UseBasicParsing
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [System.IO.Compression.ZipFile]::OpenRead($apkZip)
    try {
        $entry = $zip.Entries | Where-Object { $_.FullName -eq "lib/arm64-v8a/libdxcompiler.so" } | Select-Object -First 1
        if (-not $entry) { throw "lib/arm64-v8a/libdxcompiler.so not found in split2 APK." }
        [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $dxcSo, $true)
    } finally {
        $zip.Dispose()
    }
    Remove-Item $tmp -Recurse -Force
}

$llvmReadelf = Get-ChildItem (Join-Path $ndkPath "toolchains\llvm\prebuilt") -Recurse -Filter "llvm-readelf.exe" | Select-Object -First 1 -ExpandProperty FullName
if ($llvmReadelf) {
    $needed = (& $llvmReadelf -d $dxcSo | Select-String "NEEDED") -join "`n"
    Write-Output "libdxcompiler.so NEEDED:`n$needed"
    if ($needed -match "libc\.so\.6") { throw "libdxcompiler.so links glibc (libc.so.6) instead of Android Bionic (libc.so)!" }
}

# 4. Build & sign APK via make_apk_win.py (wraps DirectXbox-Recomp/tools/android/make_apk.py)
$makeApk = Join-Path $PSScriptRoot "make_apk_win.py"
$outApk = Join-Path $outDir "ts_collection_android.apk"
$keystore = Join-Path $repoRoot "build\android-arm64\dev_signing.p12"

$libArgs = @("--lib", $mainSo, "--lib", $dxcSo)
foreach ($hookName in @("libhook_impl.so", "libmain_hook.so", "libfile_redirect_hook.so", "libgsl_alloc_hook.so")) {
    $hookPath = Join-Path $outDir $hookName
    if (Test-Path $hookPath) {
        $libArgs += @("--lib", $hookPath)
    }
}

if ($Profileable) {
    $libArgs += "--profileable"
}

python $makeApk `
    @libArgs `
    --package "org.tscollection.app" `
    --label "TS Collection" `
    --version-code "$VersionCode" `
    --version-name "$VersionName" `
    --sdk $androidSdk `
    --keystore $keystore `
    --out $outApk
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# 5. Verify signed APK with apksigner
$apksigner = Get-ChildItem (Join-Path $androidSdk "build-tools") -Recurse -Filter "apksigner.bat" | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
if (-not $apksigner) { throw "apksigner.bat not found in Android SDK build-tools." }

& $apksigner verify --verbose $outApk
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "`n[OK] Signed Android ARM64 APK verified: $outApk" -ForegroundColor Green
exit 0
