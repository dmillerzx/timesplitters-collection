<#
.SYNOPSIS
    Idempotently applies or verifies patches in patches/ against external submodules.
#>
[CmdletBinding()]
param(
    [switch]$Check
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot

$targets = @(
    @{ SubDir = "external\DirectXbox-Recomp"; PatchDir = "patches\directxbox-recomp" },
    @{ SubDir = "external\DirectXbox-Recomp\third_party\SDL"; PatchDir = "patches\sdl3" }
)

foreach ($t in $targets) {
    $subDir = Join-Path $repoRoot $t.SubDir
    $patchDir = Join-Path $repoRoot $t.PatchDir
    if (-not (Test-Path $patchDir)) { continue }

    $patches = Get-ChildItem $patchDir -Filter "*.patch" | Sort-Object Name
    foreach ($p in $patches) {
        $prevEAP = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        $null = git -C $subDir apply --reverse --check $p.FullName 2>$null
        $rc = $LASTEXITCODE
        $ErrorActionPreference = $prevEAP
        if ($rc -eq 0) {
            Write-Host "[OK] Already applied ($($t.SubDir)): $($p.Name)" -ForegroundColor Green
            continue
        }
        $pFiles = @(Select-String -Path $p.FullName -Pattern "^\+\+\+ b/(.+)$" | ForEach-Object { $_.Matches[0].Groups[1].Value.Trim() })
        $laterStacked = $false
        foreach ($lp in $patches) {
            if ($lp.Name -le $p.Name) { continue }
            $lpFiles = @(Select-String -Path $lp.FullName -Pattern "^\+\+\+ b/(.+)$" | ForEach-Object { $_.Matches[0].Groups[1].Value.Trim() })
            if (@($pFiles | Where-Object { $lpFiles -contains $_ }).Count -gt 0) {
                $ErrorActionPreference = "Continue"
                $null = git -C $subDir apply --reverse --check $lp.FullName 2>$null
                $lrc = $LASTEXITCODE
                $ErrorActionPreference = $prevEAP
                if ($lrc -eq 0) { $laterStacked = $true; break }
            }
        }
        if ($laterStacked) {
            Write-Host "[OK] Already applied (stacked) ($($t.SubDir)): $($p.Name)" -ForegroundColor Green
            continue
        }
        if ($Check) {
            $null = git -C $subDir apply --check $p.FullName 2>$null
            if ($LASTEXITCODE -ne 0) {
                Write-Error "Patch $($p.Name) ($($t.SubDir)) is neither applied nor cleanly applicable."
                exit 1
            }
            Write-Host "[PENDING] Cleanly applicable ($($t.SubDir)): $($p.Name)" -ForegroundColor Yellow
            exit 1
        } else {
            git -C $subDir apply $p.FullName
            if ($LASTEXITCODE -ne 0) {
                Write-Error "Failed to apply $($p.Name) to $($t.SubDir)"
                exit 1
            }
            Write-Host "[APPLIED] ($($t.SubDir)) $($p.Name)" -ForegroundColor Cyan
        }
    }
}
exit 0
