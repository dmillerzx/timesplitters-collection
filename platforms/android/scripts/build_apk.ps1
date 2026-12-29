<#
.SYNOPSIS
    Packages a signed Android ARM64 APK (libmain.so + libdxcompiler.so) using make_apk.py.
#>
[CmdletBinding()]
param(
    [switch]$Profileable,
    [int]$VersionCode = 11,
    [string]$VersionName = "0.1.11-rp5"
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

# 3. Ensure 16 KB-aligned Android Bionic arm64 libdxcompiler.so exists
$dxcLibDir = Join-Path $repoRoot "build\android-deps\dxc\lib"
$dxcSo = Join-Path $dxcLibDir "libdxcompiler.so"
if (-not (Test-Path $dxcSo)) {
    throw "Missing 16 KB-aligned Android arm64 libdxcompiler.so at $dxcSo. Build it via WSL2: wsl bash platforms/android/scripts/build_dxc_arm64.sh"
}

$llvmReadelf = Get-ChildItem (Join-Path $ndkPath "toolchains\llvm\prebuilt") -Recurse -Filter "llvm-readelf.exe" | Select-Object -First 1 -ExpandProperty FullName
if (-not $llvmReadelf) {
    throw "llvm-readelf.exe not found in Android NDK ($ndkPath); cannot verify 16 KB ELF alignment."
}

$needed = (& $llvmReadelf -d $dxcSo | Select-String "NEEDED") -join "`n"
Write-Output "libdxcompiler.so NEEDED:`n$needed"
if ($needed -match "libc\.so\.6") { throw "libdxcompiler.so links glibc (libc.so.6) instead of Android Bionic (libc.so)!" }

# 4. Build & sign APK via make_apk_win.py (wraps DirectXbox-Recomp/tools/android/make_apk.py)
$makeApk = Join-Path $PSScriptRoot "make_apk_win.py"
$outApk = Join-Path $outDir "ts_collection_android.apk"
$keystore = Join-Path $repoRoot "build\android-arm64\dev_signing.p12"

$packagedSos = @($mainSo, $dxcSo)
$libArgs = @("--lib", $mainSo, "--lib", $dxcSo)
foreach ($hookName in @("libhook_impl.so", "libmain_hook.so", "libfile_redirect_hook.so", "libgsl_alloc_hook.so")) {
    $hookPath = Join-Path $outDir $hookName
    if (Test-Path $hookPath) {
        $packagedSos += $hookPath
        $libArgs += @("--lib", $hookPath)
    }
}

# Verify Android 15+ 16 KB (0x4000) PT_LOAD alignment on every packaged .so
foreach ($soPath in $packagedSos) {
    $loads = & $llvmReadelf -l $soPath | Select-String "^\s*LOAD\s"
    if (-not $loads) { throw "No PT_LOAD segments found in $soPath" }
    foreach ($line in $loads) {
        $alignHex = ($line.Line.Trim() -split "\s+")[-1]
        $alignVal = [Convert]::ToInt64($alignHex, 16)
        if ($alignVal -lt 16384 -or ($alignVal % 16384) -ne 0) {
            throw "16 KB ELF alignment check FAILED for $(Split-Path -Leaf $soPath): PT_LOAD Align=$alignHex (need >= 0x4000). Rebuild with -Wl,-z,max-page-size=16384 (for DXC run platforms/android/scripts/build_dxc_arm64.sh)."
        }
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

# 5. Verify 16 KB zipalign + signature
$zipalign = Get-ChildItem (Join-Path $androidSdk "build-tools") -Recurse -Filter "zipalign.exe" | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
if ($zipalign) {
    & $zipalign -c -P 16 4 $outApk
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$apksigner = Get-ChildItem (Join-Path $androidSdk "build-tools") -Recurse -Filter "apksigner.bat" | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
if (-not $apksigner) { throw "apksigner.bat not found in Android SDK build-tools." }

& $apksigner verify --verbose $outApk
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "`n[OK] Signed Android ARM64 APK verified: $outApk" -ForegroundColor Green
exit 0
