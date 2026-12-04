---
name: robomongo-build-engineering
description: Use for CMake, vcpkg, MSVC, Windows build and packaging, dependency troubleshooting, and reproducible builds for the Robo 3T modernization project
compatibility: opencode
---

# Robo 3T Build Engineering

Comprehensive build engineering skill for the Robo 3T modernization project (Qt 5.15.14, CMake, vcpkg, MSVC, Windows 10/11 x64).

## Project Context

- **Qt Version**: Qt 5.15.14 LTS via vcpkg (decision D-02)
- **C++ Standard**: C++17 (decision D-03, mongocxx 4.4.0 requires C++17)
- **MongoDB Driver**: mongocxx 4.4.0 + bsoncxx via vcpkg (decision D-01)
- **OpenSSL**: 3.6.5 (vcpkg pinned)
- **libssh2**: 1.11.1 (vcpkg pinned)
- **Build System**: CMake 3.20+ with vcpkg toolchain
- **Compiler**: MSVC x64 (Visual Studio 2022 Community)
- **Packaging**: NSIS installer + Portable ZIP via CPack (decision D-05)
- **Target Platforms**: Windows 10 x64, Windows 11 x64

## Key Build Files

| File | Purpose |
|------|---------|
| `CMakeLists.txt` | Root CMake, finds Qt5, bsoncxx, mongocxx, OpenSSL, libssh2, fmt, nlohmann_json, GTest |
| `vcpkg.json` | Manifest with pinned dependencies and baseline `fc552522c802fb725096eae0db11a108133b08e7` |
| `build-scripts/setup-msvc.ps1` | Loads MSVC x64 developer environment |
| `build-scripts/configure-*.log` | CMake configure logs |
| `build-scripts/build-robo3t-*.log` | Build logs |
| `cmake/BrandConfig.cmake` | Brand-neutral configuration (product name, executable, IDs) |
| `cmake/RobomongoConfigurationSummary.cmake` | Build configuration summary output |

## vcpkg Dependency Management

```json
// vcpkg.json key entries
{
  "dependencies": [
    "qt5-base", "qt5-svg", "qscintilla", "boost",
    "mongo-cxx-driver",
    { "name": "mongo-c-driver", "default-features": false, "features": ["openssl"] },
    { "name": "libssh2", "version>=": "1.11.1" },
    { "name": "openssl", "version>=": "3.6.5" },
    "gtest", "fmt", "nlohmann-json"
  ],
  "overrides": [
    { "name": "mongo-c-driver", "version": "2.5.10" },
    { "name": "openssl", "version": "3.6.5" },
    { "name": "libssh2", "version": "1.11.1" }
  ],
  "builtin-baseline": "fc552522c802fb725096eae0db11a108133b08e7"
}
```

**Critical**: The baseline commit `fc552522c802fb725096eae0db11a108133b08e7` must not be changed without full regression testing.

### Override Rationale
- `mongo-c-driver 2.5.10`: Compatible with mongocxx 4.4.0 (vcpkg default may be newer)
- `openssl 3.6.5`: Security-maintained, compatible with mongo-c-driver
- `libssh2 1.11.1`: Latest stable, needed for SSH tunneling

## Standard Build Commands

```powershell
# 1. Load MSVC environment
. .\build-scripts\setup-msvc.ps1

# 2. Configure (adjust paths as needed)
cmake -S . -B D:\dev\robomongo-build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=D:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DCMAKE_BUILD_TYPE=Release

# 3. Build adapters first (smoke test)
cmake --build D:\dev\robomongo-build --config Release --target robomongo_adapters

# 4. Build main application
cmake --build D:\dev\robomongo-build --config Release --target robo3t 2>&1 | `
  Out-File build-scripts\build-robo3t.log -Encoding utf8

# 5. Run tests (when available)
cmake --build D:\dev\robomongo-build --config Release --target robomongo_unit_tests
ctest --test-dir D:\dev\robomongo-build --output-on-failure -C Release
```

## Common Build Issues & Troubleshooting

### 1. vcpkg Toolchain Not Found
```
Error: Could not find toolchain file
```
**Fix**: Ensure `vcpkg.cmake` exists at `D:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake` or update path.

### 2. MongoDB Driver Version Mismatch
```
CMake Error: Could not find package configuration file for bsoncxx/mongocxx
```
**Fix**: Verify vcpkg installed `mongo-cxx-driver` correctly:
```powershell
vcpkg install mongo-cxx-driver:x64-windows --overlay-ports=ports
```

### 3. Qt5 QScintilla Conflict
```
qscintilla port links against Qt6 qtbase, incompatible with Qt5 app
```
**Fix**: QScintilla 2.8.4 sources are embedded at `src/third-party/qscintilla-2.8.4/` and built against Qt5. Do NOT use vcpkg qscintilla port.

### 4. BSON Version Conflict (bsoncxx v5 vs legacy)
```
error: 'bsoncxx::v_noabi' has not been declared
```
**Fix**: Legacy code uses bsoncxx v_noabi namespace. A shim header exists. See commits `d10af8f3`, `c6fdf808`.

### 5. MSVC Warning Overload
```
/W4 produces thousands of warnings from third-party headers
```
**Fix**: Suppression list in `CMakeLists.txt` lines 20-23:
```cmake
add_compile_options(/wd4251 /wd4275 /wd4668 /wd5026 /wd5027 /wd5039 /wd5045)
add_compile_options(/wd4996 /wd4267 /wd4100 /wd4456 /wd4244 /wd4245 /wd4189 /wd4800)
```

### 6. OpenSSL 3.x API Changes
```
error: 'EVP_MD_CTX_create' is deprecated in OpenSSL 3.0
```
**Fix**: MongoDB C driver 2.5.10 handles this. Ensure override pins correct version.

## Reproducible Build Checklist

- [ ] vcpkg baseline commit recorded in `vcpkg.json`
- [ ] All overrides explicitly pinned
- [ ] CMake configure log saved (`build-scripts/configure-*.log`)
- [ ] Full build log saved (`build-scripts/build-robo3t-*.log`)
- [ ] MSVC toolchain version recorded (`VCToolsVersion`)
- [ ] Git commit SHA recorded
- [ ] Dependency inventory generated (SBOM)
- [ ] License notices collected

## Packaging (NSIS + Portable ZIP)

CPack configuration generates:
1. **NSIS Installer** (`robo3t-2.0.0-win64-setup.exe`)
   - Upgrade-safe (preserves user settings)
   - Installs to configurable path
   - Uninstaller included
2. **Portable ZIP** (`robo3t-2.0.0-win64-portable.zip`)
   - Self-contained, no installer
   - For USB/portable use

### CPack Variables (in BrandConfig.cmake)
```cmake
set(CPACK_PACKAGE_NAME "${BRAND_PRODUCT_NAME}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_NSIS_INSTALL_ROOT "${BRAND_INSTALL_DIR}")
set(CPACK_NSIS_DISPLAY_NAME "${BRAND_DISPLAY_NAME}")
set(CPACK_NSIS_PUBLISHER "${BRAND_PUBLISHER}")
set(CPACK_NSIS_URL_INFO_ABOUT "${BRAND_URL}")
```

## Clean Machine Validation

Test on fresh Windows 10/11 x64 VMs:
- No Visual Studio
- No Qt SDK
- No Node.js
- No MongoDB tools
- No inherited PATH dependencies

**Validation steps**:
1. Install NSIS package or extract ZIP
2. Launch application
3. Create connection to test MongoDB
4. Browse databases/collections
5. Run shell query
6. Edit document
7. Close/reopen, verify settings persist
8. Uninstall, verify clean removal

## Dependency Troubleshooting Workflow

```mermaid
graph TD
    A[Build Failure] --> B{Check CMake configure log}
    B -->|Missing package| C[vcpkg install <package>]
    B -->|Version conflict| D[Check vcpkg.json overrides]
    B -->|Qt module missing| E[find_package(Qt5<Module> REQUIRED)]
    B -->|Driver missing| F[Verify mongocxx/bsoncxx via vcpkg]
    C --> G[Re-run configure]
    D --> G
    E --> G
    F --> G
    G --> H{Build succeeds?}
    H -->|No| A
    H -->|Yes| I[Run smoke tests]
```

## MSVC-Specific Notes

- `/permissive-` enables standards-conforming mode (required for mongocxx)
- `/guard:cf` Control Flow Guard
- `/DYNAMICBASE` `/NXCOMPAT` ASLR/DEP
- `NOMINMAX` `WIN32_LEAN_AND_MEAN` prevent Windows.h macro pollution
- C++17 required; C++20 optional (not used)

## Integration with Other Skills

- **systematic-debugging**: When build fails, apply root cause analysis
- **test-driven-development**: Write build verification tests first
- **verifying-before-completion**: Always verify build artifacts before claiming success
- **qt-cpp-review**: Review CMakeLists.txt and build scripts for Qt best practices

## Evidence Requirements

Before declaring build task complete:
- [ ] Clean configure (no CMake errors)
- [ ] Clean build (exit code 0)
- [ ] `robomongo_adapters` target builds
- [ ] `robo3t` executable produced
- [ ] Unit tests pass (when available)
- [ ] Smoke test executable runs against MongoDB 4.2-9.0
- [ ] Build log saved with timestamp
- [ ] Artifact checksums recorded