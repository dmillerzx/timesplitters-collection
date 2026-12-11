<#
.SYNOPSIS
    Verifies local build prerequisites for PC, Android, and Xbox Dev Mode targets.
#>
[CmdletBinding()]
param()

$ErrorActionPreference = "SilentlyContinue"
$repoRoot = Split-Path -Parent $PSScriptRoot
$results = [System.Collections.Generic.List[PSCustomObject]]::new()
$hardMissing = $false

function Add-Check {
    param(
        [string]$Component,
        [string]$Role,
        [bool]$Required,
        [bool]$Found,
        [string]$Detail
    )
    $status = if ($Found) { "OK" } elseif ($Required) { "MISSING (Required)" } else { "Not Found (Optional)" }
    if (-not $Found -and $Required) { $script:hardMissing = $true }
    $script:results.Add([PSCustomObject]@{
        Component = $Component
        Role      = $Role
        Status    = $status
        Detail    = $Detail
    })
}

# 1. Core CLI tools
foreach ($tool in @(
    @{ Name = "git";    Role = "Submodules & VCS";          Req = $true },
    @{ Name = "python"; Role = "Lifter & build scripts";    Req = $true },
    @{ Name = "cmake";  Role = "Build system generator";    Req = $true },
    @{ Name = "ninja";  Role = "Fast C/C++ build backend";  Req = $false },
    @{ Name = "adb";    Role = "Android device deploy";     Req = $false },
    @{ Name = "zig";    Role = "On-device/cross C linker";  Req = $false }
)) {
    $cmd = Get-Command $tool.Name
    Add-Check -Component $tool.Name -Role $tool.Role -Required $tool.Req -Found ([bool]$cmd) -Detail $(if ($cmd) { $cmd.Source } else { "-" })
}

# 2. Python capstone module
$capstoneVer = & python -c "import capstone; print(capstone.__version__)" 2>$null
$hasCapstone = ($LASTEXITCODE -eq 0 -and -not [string]::IsNullOrWhiteSpace($capstoneVer))
Add-Check -Component "python-capstone" -Role "x86 disassembler (lifter)" -Required $true -Found $hasCapstone -Detail $(if ($hasCapstone) { "capstone $capstoneVer" } else { "pip install capstone" })

# 3. Visual Studio & MSVC cl.exe
$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
$vsPath = $null
if (Test-Path $vswhere) {
    $vsPath = (& $vswhere -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
    if (-not $vsPath) {
        $vsPath = (& $vswhere -products * -latest -property installationPath | Select-Object -First 1)
    }
}
Add-Check -Component "Visual Studio 2022" -Role "MSVC C/C++ toolchain" -Required $true -Found ([bool]$vsPath) -Detail $(if ($vsPath) { $vsPath } else { "-" })

$clPath = $null
if ($vsPath) {
    $clPath = Get-ChildItem (Join-Path $vsPath "VC\Tools\MSVC") -Recurse -Filter "cl.exe" |
        Where-Object { $_.FullName -match "Hostx64\\x64\\cl\.exe$" } |
        Select-Object -First 1 -ExpandProperty FullName
}
Add-Check -Component "cl.exe (x64)" -Role "PC & UWP x64 compiler" -Required $true -Found ([bool]$clPath) -Detail $(if ($clPath) { $clPath } else { "-" })

# 4. Windows SDK (makeappx / signtool for Xbox Dev Mode .msix)
$winSdkBin = Join-Path ${env:ProgramFiles(x86)} "Windows Kits\10\bin"
$makeappx = $null
$signtool = $null
if (Test-Path $winSdkBin) {
    $makeappx = Get-ChildItem $winSdkBin -Recurse -Filter "makeappx.exe" | Where-Object { $_.FullName -match "\\x64\\" } | Select-Object -Last 1 -ExpandProperty FullName
    $signtool = Get-ChildItem $winSdkBin -Recurse -Filter "signtool.exe" | Where-Object { $_.FullName -match "\\x64\\" } | Select-Object -Last 1 -ExpandProperty FullName
}
Add-Check -Component "makeappx.exe" -Role "Xbox Dev Mode MSIX packager" -Required $false -Found ([bool]$makeappx) -Detail $(if ($makeappx) { $makeappx } else { "-" })
Add-Check -Component "signtool.exe" -Role "Xbox Dev Mode MSIX signing" -Required $false -Found ([bool]$signtool) -Detail $(if ($signtool) { $signtool } else { "-" })

# 5. Android SDK / NDK
$androidSdk = @($env:ANDROID_HOME, $env:ANDROID_SDK_ROOT, "C:\Android\Sdk", (Join-Path $env:LOCALAPPDATA "Android\Sdk")) |
    Where-Object { -not [string]::IsNullOrWhiteSpace($_) -and (Test-Path $_) } |
    Select-Object -First 1
$ndkPath = $env:ANDROID_NDK_HOME
if (-not $ndkPath -and $androidSdk -and (Test-Path (Join-Path $androidSdk "ndk"))) {
    $ndkDir = Get-ChildItem (Join-Path $androidSdk "ndk") -Directory | Sort-Object Name -Descending | Select-Object -First 1
    if ($ndkDir) { $ndkPath = $ndkDir.FullName }
}
Add-Check -Component "Android SDK" -Role "Android APK builds" -Required $false -Found ([bool]$androidSdk) -Detail $(if ($androidSdk) { $androidSdk } else { "-" })
Add-Check -Component "Android NDK" -Role "ARM64 native engine/title" -Required $false -Found ([bool]$ndkPath) -Detail $(if ($ndkPath) { $ndkPath } else { "-" })

# 6. Optional Vulkan SDK
$vkSdk = $env:VULKAN_SDK
Add-Check -Component "VULKAN_SDK" -Role "PC Vulkan backend (optional on Win)" -Required $false -Found (-not [string]::IsNullOrWhiteSpace($vkSdk) -and (Test-Path $vkSdk)) -Detail $(if ($vkSdk) { $vkSdk } else { "Using D3D11 on Windows" })

# 7. XbSymbolDatabase built binary
$xbSymDir = Join-Path $repoRoot "external\DirectXbox-Recomp\third_party\XbSymbolDatabase\build"
$xbSymExe = $null
if (Test-Path $xbSymDir) {
    $xbSymExe = Get-ChildItem $xbSymDir -Recurse -Filter "*XbSymbol*.exe" | Select-Object -First 1 -ExpandProperty FullName
    if (-not $xbSymExe) {
        $xbSymExe = Get-ChildItem $xbSymDir -Recurse -Filter "*.exe" | Select-Object -First 1 -ExpandProperty FullName
    }
}
Add-Check -Component "XbSymbolDatabase" -Role "XDK symbol scanner binary" -Required $false -Found ([bool]$xbSymExe) -Detail $(if ($xbSymExe) { $xbSymExe } else { "Not built yet" })

$results | Format-Table -AutoSize

if ($hardMissing) {
    Write-Error "One or more required PC build prerequisites are missing."
    exit 1
}
Write-Host "Core PC build prerequisites satisfied." -ForegroundColor Green
exit 0
