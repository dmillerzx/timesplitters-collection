<#
.SYNOPSIS
    Installs ts_collection_android.apk and pushes libts2.so or libtsfp.so as libgame.so to a connected Android device.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("ts2", "tsfp")]
    [string]$Title,
    [string]$Serial
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
$adb = (Get-Command adb -ErrorAction SilentlyContinue).Source
if (-not $adb) {
    $wsAdb = Join-Path (Split-Path -Parent (Split-Path -Parent $repoRoot)) "platform-tools\adb.exe"
    if (Test-Path $wsAdb) { $adb = $wsAdb }
}
if (-not $adb) { throw "adb not found." }

if (-not $Serial) {
    $devLine = (& $adb devices | Select-String "\tdevice$" | Select-Object -First 1)
    if (-not $devLine) { throw "No connected Android device found." }
    $Serial = ($devLine.Line -split "\s+")[0]
}

$outDir = Join-Path $repoRoot "build\android-arm64\out"
$apk = Join-Path $outDir "ts_collection_android.apk"
$titleSo = Join-Path $outDir "lib$Title.so"
if (-not (Test-Path $apk)) { throw "APK not found: $apk (run build_apk.ps1 first)." }
if (-not (Test-Path $titleSo)) { throw "Title SO not found: $titleSo (run build_android_libs.ps1 first)." }

$pkg = "org.tscollection.app"
Write-Host "Installing APK onto $Serial..." -ForegroundColor Cyan
& $adb -s $Serial install -r $apk
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$extFiles = "/sdcard/Android/data/$pkg/files"
& $adb -s $Serial shell "mkdir -p $extFiles"
& $adb -s $Serial push $titleSo "$extFiles/libgame.so"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "[OK] Deployed $Title to $Serial ($extFiles/libgame.so)." -ForegroundColor Green
Write-Host "Launch with: adb -s $Serial shell monkey -p $pkg -c android.intent.category.LAUNCHER 1"
Write-Host "Logs:        adb -s $Serial logcat -s SDL xboxrecomp-build"
