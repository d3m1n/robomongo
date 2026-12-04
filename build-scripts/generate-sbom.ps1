# Generates a machine-readable SBOM (SPDX 2.3 JSON) and third-party notices
# from the vcpkg manifest mode installation used by this project.
#
# Source of truth: <vcpkg_installed>/vcpkg/status  (canonical installed state,
# includes transitive dependencies) plus the shipping license evidence found in
# <vcpkg_installed>/<triplet>/share/<port>/copyright.
#
# License identifiers are only asserted when the copyright text is actually
# recognized; anything else is reported honestly as NOASSERTION (SPDX) so no
# license is ever fabricated.
#
# Usage:
#   .\build-scripts\generate-sbom.ps1
#   .\build-scripts\generate-sbom.ps1 -InstalledDir "D:\dev\robomongo-build\vcpkg_installed" -OutDir "release\sbom"
#
# Outputs (in -OutDir):
#   SBOM.spdx.json           SPDX 2.3 JSON document (all installed packages)
#   THIRD-PARTY-NOTICES.txt  redistribution-ready license notices per package
#   packages.txt             plain inventory (name version license)

param(
    [string]$InstalledDir = "D:\dev\robomongo-build\vcpkg_installed",
    [string]$ManifestPath = (Join-Path $PSScriptRoot "..\vcpkg.json"),
    [string]$OutDir = (Join-Path $PSScriptRoot "..\release\sbom"),
    [string]$Triplet = "x64-windows",
    # Per-package notice truncation cap (chars) to keep pathological license
    # files from exploding the document; truncation is explicitly marked.
    [int]$MaxNoticeChars = 65536
)

$ErrorActionPreference = "Stop"

# ---------------------------------------------------------------- validations

$statusFile = Join-Path $InstalledDir "vcpkg\status"
$shareDir = Join-Path $InstalledDir $Triplet
if (-not (Test-Path $statusFile)) {
    throw "vcpkg status file not found: $statusFile (manifest-mode install tree expected)"
}
if (-not (Test-Path $shareDir)) {
    throw "vcpkg installed triplet dir not found: $shareDir"
}
if (-not (Test-Path $ManifestPath)) {
    throw "vcpkg manifest not found: $ManifestPath"
}

$manifest = Get-Content $ManifestPath -Raw -Encoding utf8 | ConvertFrom-Json
$projectVersion = $manifest.version
$directDeps = @()
foreach ($dep in $manifest.dependencies) {
    if ($dep -is [string]) { $directDeps += $dep }
    elseif ($dep.name) { $directDeps += $dep.name }
}

# ------------------------------------------------------------- status parsing

# Parse the vcpkg status file: blank-line-separated paragraphs of "Key: value"
# lines. Only paragraphs whose Status marks them installed are reported.
function Read-VcpkgStatus([string]$path) {
    $packages = @()
    $current = $null
    foreach ($line in Get-Content $path -Encoding utf8) {
        if ($line -match '^\s*$') {
            if ($current) { $packages += $current; $current = $null }
            continue
        }
        $idx = $line.IndexOf(':')
        if ($idx -lt 1) { continue }
        $key = $line.Substring(0, $idx).Trim()
        $value = $line.Substring($idx + 1).Trim()
        if ($key -eq 'Package') {
            $current = @{
                Name = $value; Version = ''; PortVersion = '0'
                Architecture = ''; Description = ''; Depends = @(); Status = ''
                IsFeature = $false
            }
            continue
        }
        if ($null -eq $current) { continue }
        switch ($key) {
            'Version'      { $current.Version = $value }
            'Port-Version' { $current.PortVersion = $value }
            'Architecture' { $current.Architecture = $value }
            'Description'  { $current.Description = $value }
            'Depends'      { $current.Depends = @($value -split ',\s*' | Where-Object { $_ }) }
            'Status'       { $current.Status = $value }
            # Feature paragraphs repeat "Package: <name>" without a Version:
            # they describe an installed *feature* of the parent package, not a
            # separate package. Mark and filter them out to avoid duplicates.
            'Feature'      { $current.IsFeature = $true }
        }
    }
    if ($current) { $packages += $current }
    return @($packages | Where-Object {
        (-not $_.IsFeature) -and $_.Status -match 'installed' -and $_.Architecture -eq $Triplet
    })
}

$packages = Read-VcpkgStatus $statusFile
if ($packages.Count -eq 0) {
    throw "no installed packages found in $statusFile for triplet $Triplet"
}

# ------------------------------------------------------------ license detection

# Conservative keyword -> SPDX identifier mapping. A license is only asserted
# when its identifying text is actually found in the copyright file. Patterns
# use (?s) where the canonical text wraps across lines.
$licenseSignatures = @(
    @{ Id = 'Apache-2.0';        Pattern = 'Apache License\s+Version 2' },
    @{ Id = 'BSL-1.0';           Pattern = '(?i)Boost Software License' },
    @{ Id = 'MIT';               Pattern = '(?i)Permission is hereby granted, free of charge' },
    @{ Id = 'BSD-3-Clause WITH PCRE2-exception'; Pattern = '(?i)BSD-3-Clause WITH PCRE2-exception' },
    @{ Id = 'BSD-3-Clause';      Pattern = '(?si)Redistribution\s+and\s+use\s+in\s+source\s+and\s+binary\s+forms.*?neither\s+the\s+name' },
    @{ Id = 'bzip2-1.0.8';       Pattern = '(?si)bzip2.{0,400}Julian\s+R\s+Seward' },
    @{ Id = 'BSD-2-Clause';      Pattern = '(?si)Redistribution\s+and\s+use\s+in\s+source\s+and\s+binary\s+forms,\s+with\s+or\s+without\s+modification,\s+are\s+permitted\s+provided\s+that\s+the\s+following\s+conditions\s+are\s+met' },
    @{ Id = 'ISC';               Pattern = '(?si)Permission to use, copy, modify, and/or distribute this software for any\s+purpose' },
    @{ Id = 'Zlib';              Pattern = '(?si)this software is provided .as-is., without any express or implied\s+warranty' },
    @{ Id = 'GPL-2.0-only';      Pattern = 'Version 2, June 1991' },
    @{ Id = 'GPL-3.0-only';      Pattern = 'GNU GENERAL PUBLIC LICENSE\s+Version 3' },
    @{ Id = 'LGPL-2.1-only';     Pattern = 'GNU LESSER GENERAL PUBLIC LICENSE\s+Version 2\.1' },
    @{ Id = 'LGPL-3.0-only';     Pattern = 'GNU LESSER GENERAL PUBLIC LICENSE\s+Version 3' },
    @{ Id = 'MPL-2.0';           Pattern = 'Mozilla Public License Version 2' },
    @{ Id = 'OpenSSL';           Pattern = '(?i)OPENSSL LICENSE|SSLeay license' },
    @{ Id = 'libpng-2.0';        Pattern = '(?i)PNG Reference Library License version 2' },
    @{ Id = 'Curl';              Pattern = '(?i)COPYRIGHT AND PERMISSION NOTICE\s+Copyright \(c\) 1996 - \d{4}, Daniel Stenberg' },
    @{ Id = 'Unlicense';         Pattern = '(?i)This is free and unencumbered software released into the public domain' },
    @{ Id = 'Unicode-3.0';       Pattern = '(?i)UNICODE LICENSE V3' },
    @{ Id = 'PSF-2.0';           Pattern = '(?i)PYTHON SOFTWARE FOUNDATION LICENSE VERSION 2' },
    @{ Id = 'blessing';          Pattern = '(?i)SQLite is in the Public Domain' },
    @{ Id = 'PostgreSQL';        Pattern = '(?i)Portions Copyright \(c\) \d{4}-\d{4}, PostgreSQL Global Development Group' },
    @{ Id = '(AFL-2.1 OR GPL-2.0-or-later)'; Pattern = '(?i)Academic Free\s+License version 2\.1' }
)

function Get-LicenseText([string]$portName) {
    $candidates = @(
        (Join-Path $shareDir "share\$portName\copyright"),
        (Join-Path $shareDir "share\$portName\copyright.dist"),
        (Join-Path $shareDir "share\$portName\LICENSE")
    )
    foreach ($candidate in $candidates) {
        if (Test-Path $candidate) {
            try {
                return Get-Content $candidate -Raw -Encoding utf8 -ErrorAction Stop
            } catch {
                # Fall through to the next candidate; last resort below.
            }
        }
    }
    return $null
}

function Get-LicenseId([string]$text) {
    if (-not $text) { return 'NOASSERTION' }
    foreach ($signature in $licenseSignatures) {
        if ($text -match $signature.Pattern) { return $signature.Id }
    }
    return 'NOASSERTION'
}

$entries = @()
foreach ($pkg in $packages) {
    $licenseText = Get-LicenseText $pkg.Name
    $entries += [pscustomobject]@{
        Name        = $pkg.Name
        Version     = if ($pkg.Version) { "$($pkg.Version)" } else { 'unknown' }
        PortVersion = $pkg.PortVersion
        Description = $pkg.Description
        Depends     = $pkg.Depends
        IsDirect    = $directDeps -contains $pkg.Name
        LicenseId   = Get-LicenseId $licenseText
        LicenseText = $licenseText
    }
}

# ------------------------------------------------------------------ SBOM (SPDX)

function New-SpdxRef([string]$name) {
    $ref = ($name -replace '[^A-Za-z0-9.-]', '-')
    return "SPDXRef-Package-$ref"
}

$nowUtc = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
$namespace = "https://robomongo.org/spdx/robomongo/$projectVersion/$((Get-Date).ToUniversalTime().ToString('yyyyMMddHHmmss'))"

$spdxPackages = foreach ($entry in $entries) {
    $firstCopyrightLine = 'NOASSERTION'
    if ($entry.LicenseText) {
        $line = ($entry.LicenseText -split "`r?`n" | Where-Object { $_.Trim() } | Select-Object -First 1)
        if ($line) { $firstCopyrightLine = $line.Trim() }
    }
    [ordered]@{
        SPDXID             = New-SpdxRef $entry.Name
        name               = $entry.Name
        versionInfo        = $entry.Version
        downloadLocation   = 'NOASSERTION'
        filesAnalyzed      = $false
        licenseConcluded   = $entry.LicenseId
        licenseDeclared    = 'NOASSERTION'
        copyrightText      = $firstCopyrightLine
        supplier           = 'NOASSERTION'
        primaryPackagePurpose = 'LIBRARY'
        comment            = if ($entry.IsDirect) { 'direct dependency of robomongo (vcpkg manifest)' } else { 'transitive dependency (vcpkg manifest mode)' }
    }
}

$relationships = @(
    [ordered]@{
        spdxElementId = 'SPDXRef-DOCUMENT'
        relationshipType = 'DESCRIBES'
        relatedSpdxElement = 'SPDXRef-Package-robomongo'
    }
)
$relationships += foreach ($entry in $entries) {
    [ordered]@{
        spdxElementId = 'SPDXRef-Package-robomongo'
        relationshipType = 'DEPENDS_ON'
        relatedSpdxElement = New-SpdxRef $entry.Name
    }
}

$spdx = [ordered]@{
    spdxVersion       = 'SPDX-2.3'
    dataLicense       = 'CC0-1.0'
    SPDXID            = 'SPDXRef-DOCUMENT'
    name              = "robomongo-$projectVersion"
    documentNamespace = $namespace
    creationInfo      = [ordered]@{
        created       = $nowUtc
        creators      = @('Tool: build-scripts/generate-sbom.ps1 (vcpkg manifest-mode inventory)')
        licenseListVersion = '3.25'
    }
    packages          = @($spdxPackages) + @([ordered]@{
        SPDXID             = 'SPDXRef-Package-robomongo'
        name               = 'robomongo'
        versionInfo        = $projectVersion
        downloadLocation   = 'NOASSERTION'
        filesAnalyzed      = $false
        licenseConcluded   = 'NOASSERTION'
        licenseDeclared    = 'NOASSERTION'
        copyrightText      = 'NOASSERTION'
        supplier           = 'NOASSERTION'
        primaryPackagePurpose = 'APPLICATION'
        comment            = 'Robo 3T modernization project root package'
    })
    relationships     = $relationships
    comment           = "Generated from vcpkg manifest-mode install state ($InstalledDir, triplet $Triplet); $($entries.Count) installed packages. License identifiers asserted only from recognized copyright text; otherwise NOASSERTION."
}

# --------------------------------------------------------------- notices (TXT)

$noticeHeader = @"
Third-party notices for Robo 3T (modernized fork)
==================================================

Generated from the vcpkg manifest-mode installation
  manifest : vcpkg.json (project version $projectVersion)
  triplet  : $Triplet
  packages : $($entries.Count)

This application depends on the third-party packages listed below. Each
section contains the package name and version, the license identifier when
the license text could be recognized (otherwise NOASSERTION), and the
license/copyright text as shipped by vcpkg. This file is provided to satisfy
redistribution obligations; consult the package documentation for details.

"@

$noticeParts = [System.Collections.Generic.List[string]]::new()
$noticeParts.Add($noticeHeader)
foreach ($entry in ($entries | Sort-Object Name)) {
    $direct = if ($entry.IsDirect) { 'direct' } else { 'transitive' }
    $section = New-Object System.Text.StringBuilder
    [void]$section.AppendLine('----------------------------------------------------------------')
    [void]$section.AppendLine("$($entry.Name)  version $($entry.Version)  [$direct]")
    [void]$section.AppendLine("License: $($entry.LicenseId)")
    if ($entry.Description) {
        [void]$section.AppendLine(($entry.Description -split "`r?`n" | Select-Object -First 1))
    }
    [void]$section.AppendLine()
    $text = $entry.LicenseText
    if ($text) {
        if ($text.Length -gt $MaxNoticeChars) {
            [void]$section.AppendLine($text.Substring(0, $MaxNoticeChars))
            [void]$section.AppendLine()
            [void]$section.AppendLine("[... notice truncated at $MaxNoticeChars characters; see the package sources for the full text ...]")
        } else {
            [void]$section.AppendLine($text)
        }
    } else {
        [void]$section.AppendLine('(no copyright file shipped by vcpkg for this package; license: NOASSERTION)')
    }
    [void]$section.AppendLine()
    $noticeParts.Add($section.ToString())
}
$thirdPartyNotices = ($noticeParts -join [Environment]::NewLine)

# ------------------------------------------------------------------ write out

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$spdxPath = Join-Path $OutDir 'SBOM.spdx.json'
$noticesPath = Join-Path $OutDir 'THIRD-PARTY-NOTICES.txt'
$inventoryPath = Join-Path $OutDir 'packages.txt'

$spdx | ConvertTo-Json -Depth 6 -Compress:$false | Set-Content $spdxPath -Encoding utf8
$thirdPartyNotices | Set-Content $noticesPath -Encoding utf8
$inventory = $entries | Sort-Object Name | ForEach-Object {
    '{0} {1} {2}' -f $_.Name, $_.Version, $_.LicenseId
}
$inventory | Set-Content $inventoryPath -Encoding utf8

# ------------------------------------------------------------------ verify

# Re-parse the SPDX document to prove it is valid JSON before declaring success.
$reparsed = Get-Content $spdxPath -Raw -Encoding utf8 | ConvertFrom-Json
if ($reparsed.spdxVersion -ne 'SPDX-2.3') { throw 'SPDX self-check failed: wrong spdxVersion' }
if ($reparsed.packages.Count -ne ($entries.Count + 1)) { throw 'SPDX self-check failed: package count mismatch' }

$identified = ($entries | Where-Object { $_.LicenseId -ne 'NOASSERTION' }).Count
$noassert = $entries.Count - $identified
$directCount = ($entries | Where-Object IsDirect).Count

Write-Output "SBOM generated: $spdxPath ($($reparsed.packages.Count) package entries)"
Write-Output "Notices:        $noticesPath"
Write-Output "Inventory:      $inventoryPath"
Write-Output "Packages: $($entries.Count) total ($directCount direct, $($entries.Count - $directCount) transitive); licenses identified: $identified; NOASSERTION: $noassert"
if ($identified -eq 0) { throw 'license detection identified nothing - copyright files missing from install tree?' }
