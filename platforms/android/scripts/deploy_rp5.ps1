<#
.SYNOPSIS
    Installs ts_collection_android.apk, pushes libts2.so or libtsfp.so as libgame.so,
    writes recomp_env.txt, and syncs BYOD game files to a connected Android device.
#>
[CmdletBinding()]
param(
    [ValidateSet("ts2", "tsfp", "all")]
    [string]$Title = "all",
    [string]$Serial,
    [string]$TurnipZip = "",
    [ValidateSet("2x", "3x", "1x", "auto")]
    [string]$Preset = "2x",
    [int]$ResScale = 0,
    [switch]$SkipGameSync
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

$titles = if ($Title -eq "all") { @("ts2", "tsfp") } else { @($Title) }
$outDir = Join-Path $repoRoot "build\android-arm64\out"
$apk = Join-Path $outDir "ts_collection_android.apk"
if (-not (Test-Path $apk)) { throw "APK not found: $apk (run build_apk.ps1 first)." }
foreach ($t in $titles) {
    $titleSo = Join-Path $outDir "lib$t.so"
    if (-not (Test-Path $titleSo)) { throw "Title SO not found: $titleSo (run build_android_libs.ps1 first)." }
}

$pkg = "org.tscollection.app"
Write-Host "Installing APK onto $Serial..." -ForegroundColor Cyan
& $adb -s $Serial install -r $apk
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$extFiles = "/sdcard/Android/data/$pkg/files"
& $adb -s $Serial shell "mkdir -p '$extFiles'"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if ($ResScale -le 0) {
    switch ($Preset) {
        "1x" { $ResScale = 1 }
        "2x" { $ResScale = 2 }
        "3x" { $ResScale = 3 }
        "auto" {
            $wmOut = (& $adb -s $Serial shell "wm size" 2>$null) -join "`n"
            $heightPx = 1080
            if ($wmOut -match "(\d+)x(\d+)") {
                $wPx = [int]$Matches[1]
                $hPx = [int]$Matches[2]
                $heightPx = [Math]::Min($wPx, $hPx)
            }
            $ResScale = [int][Math]::Ceiling($heightPx / 480.0)
            if ($ResScale -lt 1) { $ResScale = 1 }
            if ($ResScale -gt 6) { $ResScale = 6 }
            Write-Host "[AUTO] Device display height ${heightPx}p -> RECOMP_RES_SCALE=$ResScale" -ForegroundColor Cyan
        }
    }
    if ($Preset -ne "auto") {
        Write-Host "[PRESET] $Preset -> RECOMP_RES_SCALE=$ResScale" -ForegroundColor Cyan
    }
}

$envLines = @(
    "RECOMP_WIDESCREEN=1"
    "RECOMP_WIDESCREEN_2D=side"
    "RECOMP_RES_SCALE=$ResScale"
    "RECOMP_DYN_RES=$(if ([int]$ResScale -ge 2) { 1 } else { 0 })"
    "RECOMP_FPS_OVERLAY=1"
    "RECOMP_TOUCH_CONTROLS=off"
    "RECOMP_SWAP_TIMING=1"
)

if ([string]::IsNullOrWhiteSpace($TurnipZip)) {
    $workspaceRoot = Split-Path -Parent (Split-Path -Parent $repoRoot)
    $turnipZ = Join-Path $workspaceRoot "drivers\TurnipZ-0.3.0.zip"
    $defaultTurnip = Join-Path $workspaceRoot "drivers\turnip_v24.3.0_R9v2.zip"
    if (Test-Path $turnipZ) {
        $TurnipZip = $turnipZ
    } elseif (Test-Path $defaultTurnip) {
        $TurnipZip = $defaultTurnip
    }
}

if (-not [string]::IsNullOrWhiteSpace($TurnipZip) -and (Test-Path $TurnipZip)) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [System.IO.Compression.ZipFile]::OpenRead($TurnipZip)
    $tmpDriverDir = Join-Path ([System.IO.Path]::GetTempPath()) ("turnip_" + [System.Guid]::NewGuid().ToString("N"))
    New-Item -ItemType Directory -Force -Path $tmpDriverDir | Out-Null
    try {
        $metaEntry = $zip.Entries | Where-Object { $_.FullName -eq "meta.json" } | Select-Object -First 1
        if (-not $metaEntry) { throw "meta.json not found at root of $TurnipZip" }
        $sr = New-Object System.IO.StreamReader($metaEntry.Open())
        $meta = ($sr.ReadToEnd()) | ConvertFrom-Json
        $sr.Dispose()
        $libName = $meta.libraryName
        if ([string]::IsNullOrWhiteSpace($libName)) { throw "libraryName missing in $TurnipZip meta.json" }
        $soEntry = $zip.Entries | Where-Object { $_.Name -eq $libName } | Select-Object -First 1
        if (-not $soEntry) { throw "$libName not found in $TurnipZip" }
        $localSo = Join-Path $tmpDriverDir $libName
        [System.IO.Compression.ZipFileExtensions]::ExtractToFile($soEntry, $localSo, $true)
        & $adb -s $Serial shell "mkdir -p '$extFiles/gpu_driver'"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        Write-Host "Pushing Turnip driver ($($meta.name) -> $libName)..." -ForegroundColor Cyan
        & $adb -s $Serial push $localSo "$extFiles/gpu_driver/$libName"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        $envLines += "RECOMP_ADRENO_DRIVER=$libName"
    } finally {
        $zip.Dispose()
        Remove-Item $tmpDriverDir -Recurse -Force -ErrorAction SilentlyContinue
    }
}

$envLines = @($envLines | Where-Object { $_ -notmatch '^\s*RECOMP_AUDIO_GAIN\s*=\s*0(\.0+)?\s*$' })
if ($envLines | Where-Object { $_ -match '^\s*RECOMP_AUDIO_GAIN\s*=\s*0(\.0+)?\s*$' }) {
    throw "Refusing to push recomp_env.txt with RECOMP_AUDIO_GAIN=0 to device"
}

$envTemp = [System.IO.Path]::GetTempFileName()
try {
    ($envLines -join "`n") + "`n" | Set-Content -Path $envTemp -Encoding Ascii -NoNewline
    & $adb -s $Serial push $envTemp "$extFiles/recomp_env.txt"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} finally {
    Remove-Item $envTemp -Force -ErrorAction SilentlyContinue
}

$rp5Bindings = Join-Path $repoRoot "configs\input_bindings_rp5.json"
if (Test-Path $rp5Bindings) {
    & $adb -s $Serial shell "mkdir -p '$extFiles/user'"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & $adb -s $Serial push $rp5Bindings "$extFiles/user/input_bindings.json"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

foreach ($t in $titles) {
    $titleSo = Join-Path $outDir "lib$t.so"
    $remoteTitleDir = "$extFiles/$t"
    $remoteGame = "$remoteTitleDir/game"
    & $adb -s $Serial shell "mkdir -p '$remoteTitleDir'"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    if ($t -eq "ts2") {
        & $adb -s $Serial shell "if [ -f '$extFiles/game/default.xbe' ] && [ ! -f '$remoteGame/default.xbe' ]; then mv '$extFiles/game' '$remoteGame'; fi"
    }
    & $adb -s $Serial shell "mkdir -p '$remoteGame'"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    Write-Host "Pushing lib$t.so -> $remoteTitleDir/libgame.so..." -ForegroundColor Cyan
    & $adb -s $Serial push $titleSo "$remoteTitleDir/libgame.so"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if (-not $SkipGameSync) {
        $gameSrc = Join-Path $repoRoot "private\games\$t"
        if (-not (Test-Path (Join-Path $gameSrc "default.xbe"))) {
            throw "BYOD game files not found at $gameSrc (missing default.xbe)."
        }
        Write-Host "Scanning existing $t game files on $Serial..." -ForegroundColor Cyan
        $existing = @{}
        $remoteList = & $adb -s $Serial shell "find '$remoteGame' -type f -exec stat -c '%s|%n' {} + 2>/dev/null"
        foreach ($line in $remoteList) {
            $parts = ($line -split "\|", 2)
            if ($parts.Count -eq 2) {
                $sz = 0L
                if ([long]::TryParse($parts[0].Trim(), [ref]$sz)) {
                    $rel = $parts[1].Trim()
                    if ($rel.StartsWith($remoteGame + "/")) {
                        $rel = $rel.Substring($remoteGame.Length + 1)
                    }
                    $existing[$rel] = $sz
                }
            }
        }

        $localFiles = Get-ChildItem $gameSrc -Recurse -File
        $toPush = @()
        foreach ($f in $localFiles) {
            $rel = $f.FullName.Substring($gameSrc.Length + 1).Replace("\", "/")
            if (-not $existing.ContainsKey($rel) -or $existing[$rel] -ne $f.Length) {
                $toPush += @{ File = $f; Rel = $rel }
            }
        }

        Write-Host ("Game sync ({0}): {1} total files, {2} to push." -f $t, $localFiles.Count, $toPush.Count) -ForegroundColor Cyan
        if ($toPush.Count -gt 0) {
            $dirs = $toPush | ForEach-Object {
                $d = [System.IO.Path]::GetDirectoryName($_.Rel)
                if ($d) { "$remoteGame/$($d.Replace('\', '/'))" }
            } | Sort-Object -Unique
            if ($dirs) {
                $mkdirCmd = ($dirs | ForEach-Object { "'$_'" }) -join " "
                & $adb -s $Serial shell "mkdir -p $mkdirCmd"
                if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
            }
            $idx = 0
            foreach ($item in $toPush) {
                $idx++
                Write-Host ("[{0}/{1}] Pushing {2}..." -f $idx, $toPush.Count, $item.Rel)
                & $adb -s $Serial push $item.File.FullName "$remoteGame/$($item.Rel)"
                if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
            }
        }
    }
}

Write-Host "[OK] Deployed ($($titles -join ', ')) to $Serial." -ForegroundColor Green
Write-Host "Launch from RP5 home screen or: adb -s $Serial shell monkey -p $pkg -c android.intent.category.LAUNCHER 1"
Write-Host "Logs:                            adb -s $Serial logcat -s SDL xboxrecomp"
