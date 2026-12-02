# Injects the MSVC x64 developer environment into the current PowerShell session.
# Usage: . .\setup-msvc.ps2 ; kept separate so builds stay reproducible.
param(
    [string]$VsRoot = "C:\Program Files\Microsoft Visual Studio\2022\Community"
)

$vswhere = "C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $found = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($found) { $VsRoot = $found }
}

$vcvars = Join-Path $VsRoot "VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path $vcvars)) {
    throw "vcvars64.bat not found under $VsRoot"
}

# Run vcvars64.bat in cmd and import the resulting environment.
$out = cmd /c "`"$vcvars`" >nul 2>&1 && set"
foreach ($line in $out) {
    if ($line -match '^(.*?)=(.*)$') {
        Set-Item -Path "Env:$($matches[1])" -Value $matches[2]
    }
}

Write-Host "MSVC environment loaded from $VsRoot"
Write-Host ("VCToolsVersion = " + $env:VCToolsVersion)
Write-Host ("cl.exe: " + ((Get-Command cl.exe -ErrorAction SilentlyContinue).Source))
