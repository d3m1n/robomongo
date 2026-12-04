# Robo 3T build workflow script (FAST / NORMAL / FULL verification levels).
#
# Implements the mandatory verification levels from AGENTS.md
# ("Build Optimization and Execution Rules"):
#
#   FAST   (default): configure-if-needed + build only the robo3t target.
#   NORMAL           : incremental build of all targets + unit tests (CTest).
#   FULL             : configure + incremental build of all targets + unit tests + install staging.
#
# All builds are incremental by default. This script never deletes build
# directories, never cleans, and never reinstalls dependencies.
#
# Examples:
#   .\build-scripts\build-workflow.ps1                        # FAST (Ninja Release)
#   .\build-scripts\build-workflow.ps1 -Level NORMAL
#   .\build-scripts\build-workflow.ps1 -Level FULL
#   .\build-scripts\build-workflow.ps1 -Preset vs2022-release # FAST on the legacy VS tree
#   .\build-scripts\build-workflow.ps1 -Target robomongo_adapters   # FAST for one library
#   .\build-scripts\build-workflow.ps1 -Configure             # force reconfigure first
#
param(
    [ValidateSet('FAST', 'NORMAL', 'FULL')]
    [string]$Level = 'FAST',

    # Configure preset: ninja-release (default, fastest incremental) or vs2022-release (legacy VS tree).
    [ValidateSet('ninja-release', 'vs2022-release')]
    [string]$Preset = 'ninja-release',

    # Optional explicit target; defaults per level (FAST -> robo3t).
    [string]$Target = '',

    # Force a cmake configure pass (needed after changing CMakeLists.txt, vcpkg.json or toolchain settings).
    [switch]$Configure,

    # VS instance used to set up the MSVC environment. MUST be the BuildTools
    # instance: its MSVC 14.38.33130 compiler hash matches the existing vcpkg
    # install tree. Using Community (MSVC 14.39) would trigger a full vcpkg
    # dependency rebuild.
    [string]$VsRoot = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools'
)

$ErrorActionPreference = 'Continue'  # native-command stderr (e.g. cmake dev warnings) must not abort; errors are gated via $LASTEXITCODE below
$repoRoot = Split-Path -Parent $PSScriptRoot

# ---------------------------------------------------------------------------
# 1. Load the MSVC x64 environment (required by the Ninja generator).
#    Pinned to the BuildTools instance on purpose - see $VsRoot above.
# ---------------------------------------------------------------------------
. (Join-Path $PSScriptRoot 'setup-msvc.ps1') -VsRoot $VsRoot
Write-Host ("MSVC tools: " + $env:VCToolsVersion)

# ---------------------------------------------------------------------------
# 2. Configure (only when requested or when no cache exists yet).
#    Incremental rule: skip configure if the build tree is already configured.
#    CMake automatically re-runs the generate step during builds when
#    CMakeLists.txt changes; -Configure is for manifest/toolchain changes.
# ---------------------------------------------------------------------------
function Get-PresetBinaryDir([string]$Name) {
    $presets = (Get-Content (Join-Path $repoRoot 'CMakePresets.json') -Raw | ConvertFrom-Json).configurePresets
    $dir = $null
    $current = $Name
    while ($current) {
        $p = $presets | Where-Object { $_.name -eq $current }
        if (-not $p) { throw "Preset '$current' not found in CMakePresets.json" }
        if (-not $dir -and $p.binaryDir) { $dir = $p.binaryDir }
        $current = $p.inherits
    }
    if (-not $dir) { throw "Preset '$Name' has no binaryDir" }
    return ($dir -replace '\$\{sourceParentDir\}', (Split-Path -Parent $repoRoot) -replace '\$\{sourceDir\}', $repoRoot)
}

$binaryDir = Get-PresetBinaryDir $Preset
$cacheFile = Join-Path $binaryDir 'CMakeCache.txt'

if ($Configure -or -not (Test-Path $cacheFile)) {
    if (-not $Configure) { Write-Host "No CMakeCache in '$binaryDir' - configuring once." }
    $t = Measure-Command { cmake --preset $Preset 2>&1 | Tee-Object -Variable configureOut | Out-Null }
    if ($LASTEXITCODE -ne 0) { $configureOut | ForEach-Object { Write-Host $_ }; throw "cmake configure failed (preset $Preset)" }
    Write-Host ("[timing] configure preset '{0}': {1:N1}s" -f $Preset, $t.TotalSeconds)
}
else {
    Write-Host ("[skip] configure: build tree already configured at '{0}' (use -Configure to force)." -f $binaryDir)
}

# ---------------------------------------------------------------------------
# 3. Build.
# ---------------------------------------------------------------------------
function Invoke-Step([string]$Name, [scriptblock]$Block) {
    $t = Measure-Command { & $Block 2>&1 | Tee-Object -Variable stepOut | Out-Null }
    $ok = ($LASTEXITCODE -eq 0)
    if (-not $ok) { $stepOut | Select-Object -Last 60 | ForEach-Object { Write-Host $_ } }
    Write-Host ("[timing] {0}: {1:N1}s  exit={2}" -f $Name, $t.TotalSeconds, $LASTEXITCODE)
    if (-not $ok) { throw "$Name failed (exit $LASTEXITCODE)" }
    return $t.TotalSeconds
}

switch ($Level) {
    'FAST' {
        if ($Target -eq '') { $Target = 'robo3t' }
        $buildPreset = "${Preset}-fast"
        Invoke-Step "FAST build (target $Target, preset $buildPreset)" {
            cmake --build --preset $buildPreset 2>&1
        } | Out-Null
    }
    'NORMAL' {
        Invoke-Step "NORMAL build (all targets, incremental, preset $Preset)" {
            cmake --build --preset "${Preset}-all" 2>&1
        } | Out-Null
        Invoke-Step "NORMAL tests (CTest)" {
            ctest --preset $Preset 2>&1
        } | Out-Null
    }
    'FULL' {
        Invoke-Step "FULL configure" { cmake --preset $Preset 2>&1 } | Out-Null
        Invoke-Step "FULL build (all targets, incremental)" {
            cmake --build --preset "${Preset}-all" 2>&1
        } | Out-Null
        Invoke-Step "FULL tests (CTest)" {
            ctest --preset $Preset 2>&1
        } | Out-Null
        # Multi-config generator: install must pin the configuration (else Debug).
        $installArgs = @('--build', $binaryDir, '--target', 'install')
        if ($Preset -like 'vs2022-release*') { $installArgs += @('--config', 'Release') }
        Invoke-Step "FULL install staging" {
            cmake @installArgs 2>&1
        } | Out-Null
    }
}

Write-Host "`nDone: $Level build on preset '$Preset' ($binaryDir)."
