<#
.SYNOPSIS
    Builds and packages the Xbox Dev Mode Spike 1 (MMIO VEH + D3D11 CoreWindow) .msix probe.
#>
[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$spikeDir = Split-Path -Parent $PSScriptRoot
$repoRoot = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $spikeDir))
$buildDir = Join-Path $repoRoot "build\xbox-spike"
$stageDir = Join-Path $buildDir "stage"
$assetsDir = Join-Path $stageDir "Assets"

New-Item -ItemType Directory -Force -Path $assetsDir | Out-Null

cmake -S $spikeDir -B $buildDir -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

cmake --build $buildDir --config Release --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Copy-Item (Join-Path $buildDir "Release\spike_mmio_d3d11.exe") $stageDir -Force
Copy-Item (Join-Path $spikeDir "AppxManifest.xml") $stageDir -Force

# Minimal valid 1x1 PNGs for UWP manifest icon slots
$tinyPngBase64 = "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk+A8AAQUBAScY42YAAAAASUVORK5CYII="
$pngBytes = [Convert]::FromBase64String($tinyPngBase64)
foreach ($name in @("StoreLogo.png", "Square150x150Logo.png", "Square44x44Logo.png")) {
    [IO.File]::WriteAllBytes((Join-Path $assetsDir $name), $pngBytes)
}

$winSdkBin = Join-Path ${env:ProgramFiles(x86)} "Windows Kits\10\bin"
$makeappx = Get-ChildItem $winSdkBin -Recurse -Filter "makeappx.exe" | Where-Object { $_.FullName -match "\\x64\\" } | Select-Object -Last 1 -ExpandProperty FullName
if (-not $makeappx) { throw "makeappx.exe not found" }

$msixPath = Join-Path $buildDir "spike_mmio_d3d11.msix"
& $makeappx pack /o /d $stageDir /p $msixPath
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Built unsigned MSIX: $msixPath" -ForegroundColor Green
Write-Host "To deploy to Xbox Dev Mode, sign with a local dev cert (signtool) or upload via Xbox Device Portal."
