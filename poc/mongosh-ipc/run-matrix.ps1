<#
.SYNOPSIS
  Runs the mongosh IPC bridge conformance suite across the MongoDB version matrix
  and writes a machine-readable compatibility report.
.USAGE
  .\run-matrix.ps1
#>
param(
    [string]$User = 'admin',
    [string]$Password = 'r0bo-test-pw'
)

$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$targets = @(
    @{ label = 'mongo42'; port = 27142; image = 'mongo:4.2' },
    @{ label = 'mongo50'; port = 27150; image = 'mongo:5.0' },
    @{ label = 'mongo60'; port = 27160; image = 'mongo:6.0' },
    @{ label = 'mongo70'; port = 27170; image = 'mongo:7.0' },
    @{ label = 'mongo80'; port = 27180; image = 'mongo:8.0' },
    @{ label = 'mongo90'; port = 27190; image = 'mongo:9.0' }
)

$report = @()
foreach ($t in $targets) {
    $uri = "mongodb://127.0.0.1:$($t.port)/test"
    Write-Host "`n### $($t.label) ($($t.image)) port $($t.port)"
    Push-Location $root
    $out = node test-bridge.js $uri $User $Password $t.label 2>&1
    $code = $LASTEXITCODE
    Pop-Location

    $lines = ($out | Out-String) -split "`n"
    $passed = ($lines | Where-Object { $_ -match '^PASS ' }).Count
    $failed = ($lines | Where-Object { $_ -match '^FAIL ' }).Count
    $failedNames = @()
    foreach ($l in ($lines | Where-Object { $_ -match '^FAIL ' })) {
        $parts = ($l -replace '^FAIL\s+', '') -split ' :: '
        if ($parts.Count -ge 1) { $failedNames += $parts[1] }
    }
    $server = ($lines | Where-Object { $_ -match 'server version reported' } | ForEach-Object { ($_ -split ' :: ')[-1] })
    $wire = ($lines | Where-Object { $_ -match 'wire version reported' } | ForEach-Object { ($_ -split ' :: ')[-1] })

    $report += [pscustomobject]@{
        label        = $t.label
        image        = $t.image
        exitCode     = $code
        passed       = $passed
        failed       = $failed
        serverVersion = ($server | Select-Object -First 1)
        wireVersion   = ($wire | Select-Object -First 1)
        failures     = $failedNames
    }
    Write-Host ("passed={0} failed={1} exit={2} server={3}" -f $passed, $failed, $code, ($server | Select-Object -First 1))
    if ($failedNames) { $failedNames | ForEach-Object { Write-Host "   FAILED: $_" } }
}

$json = $report | ConvertTo-Json -Depth 6
Set-Content -Path (Join-Path $root 'matrix-report.json') -Value $json

Write-Host "`n=== MATRIX SUMMARY ==="
$report | Format-Table label,image,serverVersion,wireVersion,passed,failed,exitCode -AutoSize
