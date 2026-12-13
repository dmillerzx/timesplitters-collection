<#
.SYNOPSIS
    Stages and packages a self-signed Xbox Dev Mode .msix from a built UWP layout.
.DESCRIPTION
    Generates AppxManifest.xml from Package.appxmanifest.in, packs the staging
    directory with Windows SDK makeappx.exe, and optionally signs with signtool.exe.
#>
param(
    [Parameter(Mandatory = $true)]
    [string]$StagingDir,

    [Parameter(Mandatory = $true)]
    [string]$OutputMsix,

    [string]$Executable = "ts_collection_uwp.exe",
    [string]$PackageName = "TimeSplittersCollection.XboxUWP",
    [string]$Publisher = "CN=TimeSplittersDev",
    [string]$PublisherDisplay = "TimeSplittersDev",
    [string]$Version = "1.0.0.0",
    [string]$PhoneProductId = "2c7f9b8e-4d5a-4f3b-9b1c-8c7e6a5d4e3f",
    [string]$PfxPath = "",
    [string]$PfxPassword = ""
)

$ErrorActionPreference = "Stop"

$SdkBinRoot = "C:\Program Files (x86)\Windows Kits\10\bin"
$MakeAppx = Get-ChildItem -Path $SdkBinRoot -Filter "makeappx.exe" -Recurse -ErrorAction SilentlyContinue |
    Where-Object { $_.FullName -match "\\x64\\" } |
    Sort-Object FullName -Descending |
    Select-Object -First 1 -ExpandProperty FullName

if (-not $MakeAppx) {
    throw "makeappx.exe (x64) not found under $SdkBinRoot"
}

$SignTool = Get-ChildItem -Path $SdkBinRoot -Filter "signtool.exe" -Recurse -ErrorAction SilentlyContinue |
    Where-Object { $_.FullName -match "\\x64\\" } |
    Sort-Object FullName -Descending |
    Select-Object -First 1 -ExpandProperty FullName

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$UwpRoot = Split-Path -Parent $ScriptDir
$TemplatePath = Join-Path $UwpRoot "Package.appxmanifest.in"

if (-not (Test-Path $TemplatePath)) {
    throw "Manifest template not found: $TemplatePath"
}
if (-not (Test-Path $StagingDir)) {
    throw "StagingDir not found: $StagingDir"
}

$Manifest = Get-Content -Path $TemplatePath -Raw -Encoding UTF8
$Manifest = $Manifest.Replace("@PACKAGE_NAME@", $PackageName)
$Manifest = $Manifest.Replace("@PUBLISHER@", $Publisher)
$Manifest = $Manifest.Replace("@VERSION@", $Version)
$Manifest = $Manifest.Replace("@PHONE_PRODUCT_ID@", $PhoneProductId)
$Manifest = $Manifest.Replace("@PUBLISHER_DISPLAY@", $PublisherDisplay)
$Manifest = $Manifest.Replace("@EXECUTABLE@", $Executable)

$ManifestOut = Join-Path $StagingDir "AppxManifest.xml"
[System.IO.File]::WriteAllText($ManifestOut, $Manifest, [System.Text.UTF8Encoding]::new($false))

# Ensure required UWP tile/logo PNG assets exist in StagingDir\Assets
$AssetsDir = Join-Path $StagingDir "Assets"
if (-not (Test-Path $AssetsDir)) {
    New-Item -ItemType Directory -Path $AssetsDir -Force | Out-Null
}
$RequiredAssets = @{
    "StoreLogo.png"        = @(50, 50)
    "Square44x44Logo.png"  = @(44, 44)
    "Square150x150Logo.png"= @(150, 150)
    "Wide310x150Logo.png"  = @(310, 150)
    "SplashScreen.png"     = @(620, 300)
}
$MissingAssets = $RequiredAssets.Keys | Where-Object { -not (Test-Path (Join-Path $AssetsDir $_)) }
if ($MissingAssets) {
    Add-Type -AssemblyName System.Drawing
    foreach ($Name in $MissingAssets) {
        $Dims = $RequiredAssets[$Name]
        $Bmp = New-Object System.Drawing.Bitmap($Dims[0], $Dims[1])
        $G = [System.Drawing.Graphics]::FromImage($Bmp)
        $G.Clear([System.Drawing.Color]::FromArgb(16, 20, 28))
        $G.Dispose()
        $Bmp.Save((Join-Path $AssetsDir $Name), [System.Drawing.Imaging.ImageFormat]::Png)
        $Bmp.Dispose()
    }
}

$OutDir = Split-Path -Parent $OutputMsix
if ($OutDir -and -not (Test-Path $OutDir)) {
    New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
}

& $MakeAppx pack /o /d $StagingDir /p $OutputMsix
if ($LASTEXITCODE -ne 0) {
    throw "makeappx failed with exit code $LASTEXITCODE"
}

if ($PfxPath) {
    if (-not $SignTool) {
        throw "signtool.exe (x64) not found under $SdkBinRoot"
    }
    $SignArgs = @("sign", "/fd", "SHA256", "/a", "/f", $PfxPath)
    if ($PfxPassword) {
        $SignArgs += @("/p", $PfxPassword)
    }
    $SignArgs += $OutputMsix
    & $SignTool @SignArgs
    if ($LASTEXITCODE -ne 0) {
        throw "signtool failed with exit code $LASTEXITCODE"
    }
}

Write-Host "Packaged MSIX: $OutputMsix"
