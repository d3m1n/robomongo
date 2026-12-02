# Build Baseline — Robo 3T (d3m1n/robomongo fork)

**Date:** 2026-12-02  
**Auditor:** Autonomous agent  
**Status:** NOT YET BUILT — baseline documents the *documented* build process and toolchain requirements; a clean build has not been attempted in this environment.

---

## Documented Build Environment (from `docs/BuildRobo3TOnWindows.md`)

| Component | Required Version | Notes |
|-----------|------------------|-------|
| OS | Windows 10 x64 / Windows 11 x64 | Target platform |
| Git | 2.7.0+ (64-bit) | "Use Git from Windows Command Prompt", checkout Windows-style |
| Visual Studio | **2017 v15.9+** (complete C++17) | Recommended 15.9.22 for Qt prebuilt compat |
| ActivePython | 3.7.4 (x64 MSI) | Required by MongoDB SCons build |
| SCons | 3.1.2+ | ZIP archive, `setup.py install` |
| CMake | 3.10.0+ | Installer, add to PATH |
| Qt | **5.12.8** (msvc2017_64 component only) | Official prebuilt binaries |
| OpenSSL | **1.1.1f** | Build from source: Perl + NASM + `perl Configure VC-WIN64A && nmake` |
| NSIS | 2.46+ (Full setup) | For `bin\pack` installer creation |
| MongoDB Shell fork | `roboshell-v4.2` branch | `git clone https://github.com/paralect/robomongo-shell.git` |

---

## Required Environment Variable

```
ROBOMONGO_CMAKE_PREFIX_PATH = <Qt_root>;<robomongo-shell_root>;<OpenSSL_root>
Example: e:\Qt\5.12.8\msvc2017_64;e:\robo-shell;e:\openssl-1.1.1f
```

**Critical path-length constraint:** All repos must be at drive root with short names (e.g. `e:\robo-shell`) to avoid `LNK1170: line in command file contains 131071 or more characters`. Workaround: set `MongoDB_OBJECTS` env var to short path.

---

## Build Steps (Documented)

### 1. Build OpenSSL
```cmd
# VS x64 Cross Tools Command Prompt
cd e:\openssl-1.1.1f
perl Configure VC-WIN64A
nmake
# Verify: libcrypto-1_1-x64.dll, libssl-1_1-x64.dll
```

### 2. Build Robo 3T Shell (robomongo-shell)
```cmd
git clone https://github.com/paralect/robomongo-shell.git
cd robomongo-shell
git checkout roboshell-v4.2
bin\build          # Release
bin\build debug    # Debug
```

### 3. Build Robo 3T
```cmd
git clone https://github.com/paralect/robomongo.git
cd robomongo
bin\configure      # cmake -G "Visual Studio 15 2017 Win64" ...
bin\build          # cmake --build . --config Release
bin\install        # Installs to build\Release\install
bin\pack           # Creates NSIS installer + ZIP (needs NSIS)
```

### 4. Run
```
build\Release\install\robo3t.exe
```

### Debug Mode
Append `debug` to any command: `bin\configure debug`, `bin\build debug`, etc.

---

## CMake Configuration (from `CMakeLists.txt` and modules)

- **Generator:** Visual Studio 15 2017 Win64 (or newer VS with compatible toolset)
- **Build types:** Release, Debug, RelWithDebInfo, MinSizeRel
- **Default build type:** RelWithDebInfo (from `RobomongoCMakeDefaults.cmake`)
- **C++ standard:** 17 (`CMAKE_CXX_STANDARD 17`)
- **Qt modules:** Core, Gui, Widgets, PrintSupport, Network, Xml, WebEngineWidgets (non-Linux)
- **MongoDB target:** INTERFACE imported target `mongodb` with object-file link libs from `.objects` list
- **OpenSSL:** Imported targets `ssl`/`crypto` via `FindOpenSSL.cmake`
- **Output binary:** `robo3t.exe` (Windows), `Robo 3T.app` (macOS), `robo3t` (Linux)

---

## Expected Output Artifacts

| Artifact | Location | Description |
|----------|----------|-------------|
| `robo3t.exe` | `build/Release/install/` | Main executable |
| Qt DLLs | `build/Release/install/` | Qt5Core, Qt5Gui, Qt5Widgets, Qt5Network, Qt5Xml, Qt5WebEngineWidgets, Qt5WebEngineCore, Qt5Quick, Qt5Qml, Qt5PrintSupport, Qt5Positioning, Qt5WebChannel + plugins |
| OpenSSL DLLs | `build/Release/install/` | `libssl-1_1-x64.dll`, `libcrypto-1_1-x64.dll` |
| `robo3t.exe` manifest/version | Embedded via `winres.rc.in` | FILEVERSION, PRODUCTVERSION, CompanyName, LegalCopyright |
| NSIS installer | `build/Release/` | `robo3t-<version>-windows-x86_64-<hash>.exe` |
| Portable ZIP | `build/Release/` | `robo3t-<version>-windows-x86_64-<hash>.zip` |

---

## Current Environment (Audit Machine)

| Tool | Available | Version | Notes |
|------|-----------|---------|-------|
| Windows | Yes | 11 Pro 10.0.26300 x64 | Target OS ✓ |
| Git | Yes | 2.52.0 | ✓ |
| Visual Studio | Yes | 2022 Community + BuildTools (MSVC 14.39.33519) | **Newer than documented** — may need toolset selection |
| CMake | Yes | 3.31.6 (via pip) | ✓ |
| Python | Yes | 3.11.0 | **Newer than 3.7.4** — SCons compatibility? |
| SCons | No | — | Must install |
| Qt | No | — | Must install 5.12.8 msvc2017_64 or build from source |
| OpenSSL | No | — | Must build 1.1.1f or newer |
| NSIS | No | — | Must install 2.46+ |
| Docker | Yes | 28.1.1 (Linux containers) | For MongoDB test instances |
| Node.js | Yes | 22.22.3 | For mongosh |
| mongosh | Yes | 2.4.2 (npm global) | Feasibility testing ✓ |

---

## Build Risks & Unknowns

1. **Toolchain mismatch:** Documented VS2017 vs available VS2022 (MSVC 14.39). Qt 5.12.8 prebuilt is for VS2017; may need to build Qt from source or use VS2017 toolset in VS2022.
2. **Python version:** SCons 3.1.2 may not support Python 3.11; may need Python 3.7.x side-by-side.
3. **MongoDB shell fork availability:** `github.com/paralect/robomongo-shell` `roboshell-v4.2` branch must exist and build with modern toolchain.
4. **Path length:** LNK1170 workaround (`MongoDB_OBJECTS` env var) must be tested.
5. **No clean build attempted yet** — this baseline is purely documentary.

---

## Next Steps for Actual Baseline

1. Install SCons, NSIS, Qt 5.12.8 (msvc2017_64), OpenSSL 1.1.1f build deps (Perl, NASM).
2. Clone robomongo-shell, build release/debug.
3. Set `ROBOMONGO_CMAKE_PREFIX_PATH` and `MongoDB_OBJECTS`.
4. Configure and build robomongo from clean checkout.
5. Record exact commands, timings, warnings, errors, output binary size, runtime DLL dependencies (via `dumpbin /dependents` or `Dependencies.exe`).
6. Run `robo3t.exe` and verify basic launch.

**This audit stops at documentary baseline per Phase 0 rules (no broad refactoring, no build attempts until reviewed).**