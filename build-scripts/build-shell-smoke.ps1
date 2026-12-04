# Builds and runs the ShellAdapter smoke test against a real MongoDB server.
#
# Defaults target the local dev layout (legacy VS tree + shared vcpkg install).
# CI overrides -SourceDir/-BuildTreeDir/-VcpkgInstalledDir to point at its own
# build tree (see agent-docs/14-CI-MONGODB-STRATEGY.md).
#
# Target server: configurable via -Uri (default: local dev container
# rmg-smoke-42, mongo:4.2 on port 27142).
param(
    [string]$Uri = "mongodb://127.0.0.1:27142",
    # Directory containing shell_adapter_smoke.cpp / ShellAdapter.cpp / ShellAdapter.h
    [string]$SourceDir = "D:\MyProjects\robomongo\src\robomongo\core\adapters",
    # Build tree whose Release/ robomongo_adapters.lib is linked in
    # (VS multi-config layout: <BuildTreeDir>\src\...\adapters\Release\*.lib)
    [string]$BuildTreeDir = "D:\dev\robomongo-build",
    # Manifest-mode vcpkg install root for the x64-windows triplet
    [string]$VcpkgInstalledDir = "D:\dev\robomongo-build\vcpkg_installed\x64-windows"
)

$ErrorActionPreference = "Stop"

$vcpkgInclude = Join-Path $VcpkgInstalledDir "include"
$includeDirs = @(
    $SourceDir,
    $vcpkgInclude,
    (Join-Path $vcpkgInclude "bsoncxx\v_noabi"),
    (Join-Path $vcpkgInclude "mongocxx\v_noabi")
)
$incArgs = $includeDirs | ForEach-Object { "/I$_" }
$adaptersLib = Join-Path $BuildTreeDir "src\robomongo\core\adapters\Release\robomongo_adapters.lib"
if (-not (Test-Path $adaptersLib)) { throw "robomongo_adapters.lib not found: $adaptersLib (build the adapters target first)" }
$libs = @(
    $adaptersLib,
    (Join-Path $VcpkgInstalledDir "lib\mongocxx1-v1-rhi-md.lib"),
    (Join-Path $VcpkgInstalledDir "lib\bsoncxx1-v1-rhi-md.lib")
)
foreach ($l in $libs) { if (-not (Test-Path $l)) { throw "required library not found: $l" } }

# Qt5Core is needed by ShellAdapter (QObject / QProcess).
$qtLib = Join-Path $VcpkgInstalledDir "lib\Qt5Core.lib"
if (-not (Test-Path $qtLib)) { throw "Qt5Core.lib not found: $qtLib" }
$qtInclude = @(
    (Join-Path $vcpkgInclude "qt5"),
    (Join-Path $vcpkgInclude "qt5\QtCore")
)

# Locate cl.exe: MSVC env var (developer prompt) -> pinned BuildTools path
# -> vswhere (CI runners / arbitrary VS installs). Join-Path on a null
# VCToolsInstallDir would throw under ErrorActionPreference=Stop, so guard it.
$clCandidates = @()
if ($env:VCToolsInstallDir) {
    $clCandidates += (Join-Path $env:VCToolsInstallDir "bin\Hostx64\x64\cl.exe")
}
$clCandidates += "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.38.33130\bin\Hostx64\x64\cl.exe"
$vswhere = "C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $vsRoot = & $vswhere -latest -property installationPath 2>$null
    if ($vsRoot) {
        Get-ChildItem (Join-Path $vsRoot "VC\Tools\MSVC") -Directory -ErrorAction SilentlyContinue |
            Sort-Object Name -Descending |
            ForEach-Object { $clCandidates += (Join-Path $_.FullName "bin\Hostx64\x64\cl.exe") }
    }
}
$cl = $clCandidates | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
if (-not $cl) { throw "cl.exe not found (VCToolsInstallDir, pinned path and vswhere all failed)" }

# Standard headers/libs require INCLUDE/LIB from the VC environment. When the
# script runs outside a developer prompt (e.g. on a CI runner), import it from
# the matched installation's vcvars64.bat.
if (-not $env:INCLUDE) {
    # Locate vcvars64.bat by walking up from cl.exe to the VS root
    # (<root>\VC\Auxiliary\Build\vcvars64.bat); no fixed level count.
    $vcvars = $null
    $probe = Split-Path -Parent $cl
    for ($i = 0; $i -lt 12 -and -not $vcvars; $i++) {
        $probe = Split-Path -Parent $probe
        if (-not $probe) { break }
        $candidate = Join-Path $probe "VC\Auxiliary\Build\vcvars64.bat"
        if (Test-Path $candidate) { $vcvars = $candidate }
    }
    if (-not $vcvars) { throw "vcvars64.bat not found above $cl (needed for INCLUDE/LIB)" }
    # /s + doubled quotes: path contains spaces and parentheses (x86)
    $envText = cmd /s /c "call ""$vcvars"" >NUL 2>&1 && set"
    foreach ($line in $envText) {
        if ($line -match '^([^=]+)=(.*)$') {
            [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process')
        }
    }
    if (-not $env:INCLUDE) { throw "failed to import VC environment (INCLUDE still empty)" }
}

# ShellAdapter declares Q_OBJECT, so it needs moc to generate the meta-object
# (the CMake build does this via AUTOMOC; a standalone smoke compile must too).
$moc = Join-Path $VcpkgInstalledDir "tools\qt5\bin\moc.exe"
if (-not (Test-Path $moc)) { throw "moc.exe not found: $moc" }
$qtMocOut = Join-Path $SourceDir "moc_ShellAdapter.cpp"
& $moc (Join-Path $SourceDir "ShellAdapter.h") -o $qtMocOut
if ($LASTEXITCODE -ne 0) { throw "moc failed" }

$allInc = $incArgs + ($qtInclude | ForEach-Object { "/I$_" })
$allLibs = $libs + @($qtLib)

$exeOut = Join-Path $SourceDir "shell_smoke.exe"
& $cl /nologo /std:c++17 /EHsc /MD /utf-8 `
    @allInc `
    (Join-Path $SourceDir "shell_adapter_smoke.cpp") (Join-Path $SourceDir "ShellAdapter.cpp") $qtMocOut `
    /Fe:$exeOut `
    /link @allLibs

if ($LASTEXITCODE -ne 0) { throw "build failed" }

# Ensure Qt5Core.dll, the Qt plugins path and mongosh are on PATH at runtime.
$env:PATH = "$VcpkgInstalledDir\bin\qt5;$VcpkgInstalledDir\bin;C:\Program Files\nodejs;$env:PATH"
& $exeOut $Uri
exit $LASTEXITCODE
