# Recursively verifies that every DLL import of every PE binary in the staged
# install tree resolves either within the tree or to a Windows system DLL.
#
# This is the acceptance gate for install staging / CPack output: a missing
# non-system DLL here means robo3t.exe shows a "System Error" dialog (or
# fails to start) on a clean machine.
#
# Usage:
#   .\build-scripts\verify-install-closure.ps1 -InstallDir "D:\MyProjects\robo3t-build-ninja\install"
#
# Exit code 0 = closure complete; 1 = missing imports (printed).
param(
    [Parameter(Mandatory = $true)]
    [string]$InstallDir
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path (Join-Path $InstallDir "robo3t.exe"))) {
    throw "robo3t.exe not found under $InstallDir"
}

# Locate dumpbin from the pinned MSVC BuildTools instance.
$cl = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC"
$dumpbin = Get-ChildItem $cl -Recurse -Filter "dumpbin.exe" -ErrorAction SilentlyContinue |
    Where-Object { $_.FullName -match "Hostx64\\x64" } |
    Select-Object -First 1 -ExpandProperty FullName
if (-not $dumpbin) { throw "dumpbin.exe not found under $cl (run setup-msvc.ps1 first)" }

# Import names that Windows itself provides on any supported OS.
# NOTE: array elements use TRAILING commas (leading commas on continuation
# lines silently produce nested arrays in PowerShell and corrupt the join).
$systemDlls = @(
    'api-ms-', 'ext-ms-', 'KERNEL32', 'USER32', 'GDI32', 'SHELL32',
    'ole32', 'OLEAUT32', 'ADVAPI32', 'WS2_32', 'CRYPT32', 'BCRYPT', 'NCRYPT', 'DNSAPI',
    'dwmapi', 'IMM32', 'WTSAPI32', 'WINMM', 'd3d11', 'dxgi', 'D3DCOMPILER_47', 'MSVCP140',
    'VCRUNTIME140', 'CONCRT140', 'UCRTBASE', 'ntdll', 'RPCRT4', 'SETUPAPI', 'VERSION',
    'shlwapi', 'comdlg32', 'WINSPOOL', 'UxTheme', 'D2D1', 'DWRITE', 'WINTRUST', 'Msimg32',
    'SECHOST', 'CFEED', 'WindowsCodecs', 'AUTHZ', 'CRYPTSP', 'netapi32', 'userenv',
    'dbghelp', 'psapi', 'MPR', 'USERENV', 'NETAPI32', 'iphlpapi', 'powrprof',
    'MFPLAT', 'dcomp', 'PROPSYS', 'apphelp', 'LZ32', 'wow64'
)
$systemDllPattern = '^(?i)' + ($systemDlls -join '|') + '$'

function Get-Imports([string]$path) {
    $out = & $dumpbin /dependents $path 2>&1
    # "Dump of file" guard: dumpbin prints import names as "    name.dll"
    $names = @($out | Select-String -Pattern '^\s{4,}(\S+\.dll)\s*$' | ForEach-Object { $_.Matches[0].Groups[1].Value })
    if ($names.Count -eq 0) {
        Write-Warning "no imports parsed from $path (unexpected output?)"
    }
    return $names
}

# Queue: robo3t.exe + all DLLs anywhere in the tree (root + plugin subdirs).
$queue = @(Get-ChildItem $InstallDir -Recurse -File |
    Where-Object { $_.Name -eq 'robo3t.exe' -or $_.Extension -eq '.dll' })
$checked = @{}
$missing = [System.Collections.Generic.SortedSet[string]]::new()

while ($queue.Count -gt 0) {
    $item = $queue[0]
    $queue = @($queue | Select-Object -Skip 1)
    if ($checked.ContainsKey($item.FullName)) { continue }
    $checked[$item.FullName] = $true

    foreach ($imp in (Get-Imports $item.FullName)) {
        if ($imp -match $systemDllPattern) { continue }
        $candidate = Join-Path $InstallDir $imp
        if (Test-Path $candidate) {
            $resolved = Get-Item $candidate
            if (-not $checked.ContainsKey($resolved.FullName)) { $queue += $resolved }
        } else {
            [void]$missing.Add("$imp  (required by $($item.Name))")
        }
    }
}

Write-Output ("Checked {0} binaries under {1}" -f $checked.Count, $InstallDir)
if ($missing.Count -gt 0) {
    Write-Output ("CLOSURE INCOMPLETE - {0} missing import(s):" -f $missing.Count)
    foreach ($m in $missing) { Write-Output ("  MISSING {0}" -f $m) }
    exit 1
}
Write-Output "CLOSURE OK - all non-system imports resolve within the install tree"
exit 0
