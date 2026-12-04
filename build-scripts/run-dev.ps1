# Launches the staged Robo 3T build for local manual testing.
#
# Usage:
#   .\build-scripts\run-dev.ps1                  # staged Ninja tree (default)
#   .\build-scripts\run-dev.ps1 -Launch $false   # only verify the staged tree
#
# The default install tree is produced by:
#   .\build-scripts\build-workflow.ps1 -Level FULL
# and already contains robo3t.exe, Qt/OpenSSL/vcpkg runtime DLLs, Qt plugin
# directories and the mongosh IPC bridge. PATH setup below is belt-and-
# suspenders so the app also starts if the staging layout changes.

param(
    [string]$InstallDir = "D:\MyProjects\robo3t-build-ninja\install",
    [string]$VcpkgBin = "D:\dev\robomongo-build\vcpkg_installed\x64-windows\bin",
    # [bool] rather than [switch] so the documented "-Launch $false" usage
    # also works under `powershell -File` (switches cannot take values there;
    # the value token would leak into the positional -InstallDir parameter).
    [bool]$Launch = $true
)

$ErrorActionPreference = "Stop"

$exe = Join-Path $InstallDir "robo3t.exe"
if (-not (Test-Path $exe)) {
    throw "robo3t.exe not found at $exe - run .\build-scripts\build-workflow.ps1 -Level FULL first"
}

# --- staged tree sanity checks --------------------------------------------
$checks = @(
    @{ Path = (Join-Path $InstallDir "bridge\bridge.js");          What = "mongosh IPC bridge" },
    @{ Path = (Join-Path $InstallDir "Qt5Core.dll");               What = "Qt runtime" },
    @{ Path = (Join-Path $InstallDir "platforms\qwindows.dll");    What = "Qt platform plugin" },
    @{ Path = (Join-Path $InstallDir "libssl-3-x64.dll");          What = "OpenSSL runtime" },
    @{ Path = (Join-Path $InstallDir "mongocxx1-v1-rhi-md.dll");   What = "mongocxx driver" },
    @{ Path = (Join-Path $InstallDir "THIRD-PARTY-NOTICES.txt");   What = "third-party notices" }
)
$problems = @()
foreach ($check in $checks) {
    if (Test-Path $check.Path) {
        Write-Output ("OK   {0}: {1}" -f $check.What, $check.Path)
    } else {
        Write-Output ("FAIL {0}: {1} (missing)" -f $check.What, $check.Path)
        $problems += $check.What
    }
}
if ($problems.Count -gt 0) {
    throw ("staged tree incomplete, missing: " + ($problems -join ", "))
}

# --- runtime PATH -----------------------------------------------------------
$env:PATH = "$InstallDir;$VcpkgBin;$env:PATH"

if (-not (Get-Command node.exe -ErrorAction SilentlyContinue)) {
    Write-Output "WARN: node.exe not on PATH - script execution (mongosh) will fall back to the legacy engine"
} elseif (-not (Test-Path "C:\Program Files\nodejs\node_modules\mongosh\bin\mongosh.js")) {
    Write-Output "WARN: mongosh package not found - script execution will fall back to the legacy engine"
} else {
    Write-Output "OK   mongosh available for script execution"
}

Write-Output "mongosh/runtime checks done."

if (-not $Launch) {
    Write-Output "Launch disabled (-Launch:`$false) - staged tree verified only."
    return
}

Write-Output "Launching $exe ..."
Start-Process -FilePath $exe -WorkingDirectory $InstallDir
Write-Output "Started. Connect via the UI, e.g. mongodb://127.0.0.1:27142 (dev container rmg-smoke-42, MongoDB 4.2)."
Write-Output "Other dev containers: 27150/5.0, 27160/6.0, 27170/7.0, 27180/8.0, 27190/9.0."
