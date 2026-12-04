# Builds and runs the MongoAdapter smoke test against a real MongoDB server.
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

$cl = Join-Path $env:VCToolsInstallDir "bin\Hostx64\x64\cl.exe"
if (-not $cl -or -not (Test-Path $cl)) { $cl = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.38.33130\bin\Hostx64\x64\cl.exe" }
if (-not (Test-Path $cl)) { throw "cl.exe not found; run from a VS developer prompt" }

& $cl /nologo /std:c++17 /EHsc /MD /utf-8 `
    @incArgs `
    "$src\mongo_adapter_smoke.cpp" "$src\MongoAdapter.cpp" `
    /Fe:"$src\smoke.exe" `
    /link @libs

if ($LASTEXITCODE -ne 0) { throw "build failed" }

$env:PATH = "D:\dev\robomongo-build\vcpkg_installed\x64-windows\bin;$env:PATH"
& "$src\smoke.exe" $Uri
exit $LASTEXITCODE
