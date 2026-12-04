# Builds and runs the ShellAdapter smoke test against a real MongoDB server.
# Target server: 127.0.0.1:27142 (container rmg-smoke-42, mongo:4.2).
param(
    [string]$Uri = "mongodb://127.0.0.1:27142"
)

$ErrorActionPreference = "Stop"

$src = "D:\MyProjects\robomongo\src\robomongo\core\adapters"
$vcpkgInclude = "D:\dev\robomongo-build\vcpkg_installed\x64-windows\include"
$includeDirs = @(
    $src,
    $vcpkgInclude,
    (Join-Path $vcpkgInclude "bsoncxx\v_noabi"),
    (Join-Path $vcpkgInclude "mongocxx\v_noabi")
)
$incArgs = $includeDirs | ForEach-Object { "/I$_" }
$libs = @(
    "D:\dev\robomongo-build\src\robomongo\core\adapters\Release\robomongo_adapters.lib",
    "D:\dev\robomongo-build\vcpkg_installed\x64-windows\lib\mongocxx1-v1-rhi-md.lib",
    "D:\dev\robomongo-build\vcpkg_installed\x64-windows\lib\bsoncxx1-v1-rhi-md.lib"
)
# Qt5Core is needed by ShellAdapter (QObject / QProcess).
$qtLib = "D:\dev\robomongo-build\vcpkg_installed\x64-windows\lib\Qt5Core.lib"
$qtInclude = @(
    (Join-Path $vcpkgInclude "qt5"),
    (Join-Path $vcpkgInclude "qt5\QtCore")
)

$cl = Join-Path $env:VCToolsInstallDir "bin\Hostx64\x64\cl.exe"
if (-not $cl -or -not (Test-Path $cl)) {
    $cl = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.38.33130\bin\Hostx64\x64\cl.exe"
}
if (-not (Test-Path $cl)) { throw "cl.exe not found; run from a VS developer prompt" }

# ShellAdapter declares Q_OBJECT, so it needs moc to generate the meta-object
# (the CMake build does this via AUTOMOC; a standalone smoke compile must too).
$moc = "D:\dev\robomongo-build\vcpkg_installed\x64-windows\tools\qt5\bin\moc.exe"
$qtMocOut = "$src\moc_ShellAdapter.cpp"
& $moc "$src\ShellAdapter.h" -o "$qtMocOut"
if ($LASTEXITCODE -ne 0) { throw "moc failed" }

$allInc = $incArgs + ($qtInclude | ForEach-Object { "/I$_" })
$allLibs = $libs + @($qtLib)

& $cl /nologo /std:c++17 /EHsc /MD /utf-8 `
    @allInc `
    "$src\shell_adapter_smoke.cpp" "$src\ShellAdapter.cpp" "$qtMocOut" `
    /Fe:"$src\shell_smoke.exe" `
    /link @allLibs

if ($LASTEXITCODE -ne 0) { throw "build failed" }

# Ensure Qt5Core.dll, the Qt plugins path and mongosh are on PATH at runtime.
$env:PATH = "D:\dev\robomongo-build\vcpkg_installed\x64-windows\bin\qt5;D:\dev\robomongo-build\vcpkg_installed\x64-windows\bin;C:\Program Files\nodejs;$env:PATH"
& "$src\shell_smoke.exe" $Uri
exit $LASTEXITCODE
