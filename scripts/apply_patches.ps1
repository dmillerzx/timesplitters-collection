<#
.SYNOPSIS
    Idempotently applies or verifies patches in patches/directxbox-recomp/ against external/DirectXbox-Recomp.
#>
[CmdletBinding()]
param(
    [switch]$Check
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$subDir = Join-Path $repoRoot "external\DirectXbox-Recomp"
$patchDir = Join-Path $repoRoot "patches\directxbox-recomp"

if (-not (Test-Path $patchDir)) {
    Write-Host "No patch directory found at $patchDir."
    exit 0
}

$patches = Get-ChildItem $patchDir -Filter "*.patch" | Sort-Object Name
foreach ($p in $patches) {
    $null = git -C $subDir apply --reverse --check $p.FullName 2>$null
    if ($LASTEXITCODE -eq 0) {
        Write-Host "[OK] Already applied: $($p.Name)" -ForegroundColor Green
        continue
    }
    if ($Check) {
        $null = git -C $subDir apply --check $p.FullName 2>$null
        if ($LASTEXITCODE -ne 0) {
            Write-Error "Patch $($p.Name) is neither applied nor cleanly applicable."
            exit 1
        }
        Write-Host "[PENDING] Cleanly applicable: $($p.Name)" -ForegroundColor Yellow
        exit 1
    } else {
        git -C $subDir apply $p.FullName
        if ($LASTEXITCODE -ne 0) {
            Write-Error "Failed to apply $($p.Name)"
            exit 1
        }
        Write-Host "[APPLIED] $($p.Name)" -ForegroundColor Cyan
    }
}
exit 0
