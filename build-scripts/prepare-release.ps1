# Assembles release-candidate artifacts from the already-verified outputs:
#   - the CPack package (ZIP) produced by cpack,
#   - the SPDX SBOM / third-party notices / package inventory produced by
#     build-scripts/generate-sbom.ps1,
#   - the CHANGELOG entry for the current version.
#
# Outputs (in -OutDir):
#   RELEASE-NOTES.md   human-readable draft release notes (changelog entry,
#                      supported MongoDB versions, SBOM summary, checksums)
#   SHA256SUMS.txt     sha256 checksums of every release artifact
#
# This script does NOT build anything and does NOT publish anything; it only
# assembles and checksums existing, previously verified artifacts (AGENTS.md
# section 10: no publishing without explicit maintainer approval).
#
# Usage:
#   .\build-scripts\prepare-release.ps1
#   .\build-scripts\prepare-release.ps1 -Package "D:\...\Robo3T-2.0.0-win64.zip" -TestedVersions "4.2.24,5.0.33,..."

param(
    # CPack package to checksum. Default: newest ZIP in the Ninja package dir.
    [string]$Package,
    [string]$SbomDir = "D:\MyProjects\robomongo\release\sbom",
    [string]$ChangelogPath = "D:\MyProjects\robomongo\CHANGELOG",
    [string]$OutDir = "D:\MyProjects\robomongo\release\rc",
    # MongoDB versions actually integration-tested for this release (evidence
    # recorded in agent-docs/IMPLEMENTATION-STATUS.md).
    [string]$TestedVersions = "4.2.24, 5.0.33, 6.0.28, 7.0.48, 8.0.38, 9.0.8",
    # Non-goals / known limitations shown verbatim in the notes.
    [string[]]$KnownLimitations = @(
        "SRV connection strings (mongodb+srv://) are not resolved yet",
        "Saved passwords from legacy versions must be re-entered once (DPAPI migration)",
        "Autocomplete still uses the legacy engine"
    )
)

$ErrorActionPreference = "Stop"

# ---------------------------------------------------------------- locate inputs
$packageDir = Split-Path -Parent (Join-Path "D:\MyProjects\robo3t-build-ninja\package" "x")
if (-not $Package) {
    $zip = Get-ChildItem "D:\MyProjects\robo3t-build-ninja\package" -Filter *.zip |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $zip) { throw "no ZIP package found in D:\MyProjects\robo3t-build-ninja\package - run cpack first" }
    $Package = $zip.FullName
}
if (-not (Test-Path $Package)) { throw "package not found: $Package" }
if (-not (Test-Path $SbomDir)) { throw "SBOM dir not found: $SbomDir (run build-scripts\generate-sbom.ps1)" }
if (-not (Test-Path $ChangelogPath)) { throw "changelog not found: $ChangelogPath" }

$spdxPath = Join-Path $SbomDir "SBOM.spdx.json"
$noticesPath = Join-Path $SbomDir "THIRD-PARTY-NOTICES.txt"
$packagesPath = Join-Path $SbomDir "packages.txt"
foreach ($f in @($spdxPath, $noticesPath, $packagesPath)) {
    if (-not (Test-Path $f)) { throw "SBOM artifact missing: $f" }
}

# ------------------------------------------------------- version + changelog
$pkgName = [System.IO.Path]::GetFileNameWithoutExtension($Package)
# Package file name convention: <Name>-<version>-<system>  (CPack default)
$version = ($pkgName -split '-')[1]
if (-not $version) { throw "cannot parse version from package name: $pkgName" }

$lines = Get-Content $ChangelogPath -Encoding utf8
# The current entry starts at the first "Robo 3T <version> (" heading and runs
# until the next heading (or end of file).
$start = -1
for ($i = 0; $i -lt $lines.Count; $i++) {
    if ($lines[$i] -match "^Robo 3T $([regex]::Escape($version)) \(") { $start = $i; break }
}
if ($start -lt 0) { throw "CHANGELOG has no entry for version $version" }
$end = $lines.Count
for ($i = $start + 1; $i -lt $lines.Count; $i++) {
    if ($lines[$i] -match '^Robo 3T [\d\.]+ \(') { $end = $i; break }
}
$changelogEntry = ($lines[$start..($end - 1)] | Where-Object { $_.Trim() -ne '' }) -join "`r`n"

# ---------------------------------------------------------------- SBOM summary
$spdx = Get-Content $spdxPath -Raw -Encoding utf8 | ConvertFrom-Json
$sbomPackages = @($spdx.packages | Where-Object { $_.name -ne 'robomongo' })
$identified = @($sbomPackages | Where-Object { $_.licenseConcluded -ne 'NOASSERTION' }).Count
$noassert = $sbomPackages.Count - $identified

# ------------------------------------------------------------------- checksums
$artifacts = @($Package, $spdxPath, $noticesPath, $packagesPath)
$sums = foreach ($f in $artifacts) {
    $h = Get-FileHash $f -Algorithm SHA256
    '{0}  {1}' -f $h.Hash.ToLower(), (Split-Path -Leaf $f)
}

# ----------------------------------------------------------------- write notes
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$now = (Get-Date).ToUniversalTime().ToString('yyyy-MM-dd')

$notes = @"
# Robo 3T $version - Release Notes (draft)

Generated $(Get-Date -Format 'yyyy-MM-dd HH:mm') by build-scripts/prepare-release.ps1
from verified artifacts; checksums below are authoritative for this draft.

## Highlights

$changelogEntry

## Supported MongoDB Server versions

Integration-tested against: $TestedVersions

## Third-party software

This release ships $([math]::Round((Get-Item $noticesPath).Length/1KB)) KB of third-party license notices and an
SPDX 2.3 SBOM covering $($sbomPackages.Count) dependency packages ($identified licenses identified,
$noassert reported honestly as NOASSERTION). Files: THIRD-PARTY-NOTICES.txt,
SBOM.spdx.json, packages.txt.

## Checksums (SHA-256)

``````
$($sums -join "`r`n")
``````

## Known limitations

$($KnownLimitations | ForEach-Object { "- $_" })

## Verification status

- Build: Ninja Release, all targets, unit tests passing (local evidence in
  agent-docs/EXECUTION-LOG.md)
- Smoke integration tests: ALL PASS on $TestedVersions
- Packaged application launch: verified from the extracted ZIP
- NOT yet verified: clean Windows 10/11 machine install (task 21),
  NSIS installer build (requires CI or a local NSIS installation)
"@

$notesPath = Join-Path $OutDir "RELEASE-NOTES.md"
$sumsPath = Join-Path $OutDir "SHA256SUMS.txt"
Set-Content $notesPath $notes -Encoding utf8
Set-Content $sumsPath ($sums -join "`r`n") -Encoding utf8

Write-Output "Release notes: $notesPath"
Write-Output "Checksums:     $sumsPath"
Write-Output "Package:       $Package ($([math]::Round((Get-Item $Package).Length/1MB,1)) MB)"
Write-Output "SBOM packages: $($sbomPackages.Count) ($identified identified, $noassert NOASSERTION)"
