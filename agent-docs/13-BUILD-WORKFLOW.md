# 13 — Build Workflow (FAST / NORMAL / FULL)

This document implements the `Build Optimization and Execution Rules` section of `AGENTS.md`.
All commands below were executed and verified on the actual Windows environment (see `agent-docs/EXECUTION-LOG.md` for evidence).

## Verified build environment (audit result)

| Item | Value |
|------|-------|
| Source dir | `D:\MyProjects\robomongo` |
| Build dir (VS / legacy, preserved) | `D:\dev\robomongo-build` |
| Build dir (Ninja / optimized) | `D:\MyProjects\robo3t-build-ninja` |
| Generator (legacy) | Visual Studio 17 2022, platform x64 |
| Generator (optimized) | Ninja |
| CMake | 3.31.6 |
| MSVC instance pinned for builds | VS 2022 **BuildTools**, MSVC **14.38.33130** |
| vcpkg | Manifest mode, toolchain `D:\dev\vcpkg\scripts\buildsystems\vcpkg.cmake`, triplet `x64-windows` |
| vcpkg install tree (shared) | `D:\dev\robomongo-build\vcpkg_installed` — reused by all presets, never reinstalled |
| vcpkg binary cache | `%LOCALAPPDATA%\vcpkg\archives` (145 archives) — reused, never deleted |
| Targets | `robo3t` (app), `robomongo_adapters`, `ssh`, `robo_unit_tests`, `qjson`, `qscintilla`, ssh helpers (`server`, `ssh_test`) |
| CPU / RAM | i7-1260P (12C/16T), 16 GB |

### Critical environment constraint (do not break)

The vcpkg install tree records a compiler hash of **MSVC 14.38.33130 from the BuildTools instance**.
The machine also has VS 2022 *Community* with MSVC **14.39.33519**.
Configuring or building with the Community environment invalidates the compiler hash and makes vcpkg **rebuild all ~186 dependencies from source** (hours).
All presets and `build-scripts/build-workflow.ps1` therefore pin the BuildTools instance. Do not change this.

## Prerequisites (one-time per shell)

```powershell
cd D:\MyProjects\robomongo
. .\build-scripts\setup-msvc.ps1 -VsRoot "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
```

The Ninja generator requires `cl.exe` on `PATH`. The legacy VS-generator preset does not.

## One-time configuration

```powershell
cmake --preset vs2022-release   # legacy tree at D:\dev\robomongo-build (no-op on existing cache)
cmake --preset ninja-release    # optimized tree at D:\MyProjects\robo3t-build-ninja
```

Notes:
- `cmake --preset vs2022-release` was verified to reproduce the existing cache values exactly (no build-affecting change) and vcpkg confirms `All requested packages are currently installed`.
- Only configure when starting a fresh tree or after changing `CMakeLists.txt`, `vcpkg.json`, or toolchain settings. Incremental builds auto-regenerate when `CMakeLists.txt` files change.

## FAST — default development mode

Build only the affected target, run only focused tests.

```powershell
# Application target only (recommended default)
cmake --build --preset ninja-release-fast           # Ninja tree
cmake --build --preset vs2022-release-fast          # legacy VS tree

# Single library while iterating on adapters
cmake --build --preset ninja-release-adapters

# Unit-test binary only
cmake --build --preset ninja-release-tests
ctest --preset ninja-release --tests-regex <TestNamePattern>   # focused test run
```

Or one command with timing:

```powershell
.\build-scripts\build-workflow.ps1                          # FAST, Ninja Release
.\build-scripts\build-workflow.ps1 -Target robomongo_adapters
.\build-scripts\build-workflow.ps1 -Preset vs2022-release   # FAST on legacy tree
```

## NORMAL — crossing component boundaries

Incremental build of all targets + unit tests.

```powershell
cmake --build --preset ninja-release-all
ctest --preset ninja-release
# equivalently: .\build-scripts\build-workflow.ps1 -Level NORMAL
```

## FULL — milestones and release preparation

Configure + incremental build of all targets + tests + install staging.

```powershell
.\build-scripts\build-workflow.ps1 -Level FULL
# raw equivalent:
cmake --preset ninja-release
cmake --build --preset ninja-release-all
ctest --preset ninja-release
cmake --build D:\MyProjects\robo3t-build-ninja --target install
```

Packaging remains a release-engineering step (`agent-docs/05-WINDOWS-BUILD.md`); it is not part of the daily build loop.

## Cache effectiveness / diagnosis

- vcpkg: a configure prints `All requested packages are currently installed.` when the shared install tree satisfies the manifest — dependencies were reused, nothing rebuilt. If you ever see `Building package ...`, **stop** and check the MSVC environment (`$env:VCToolsVersion` must be `14.38.33130`).
- Incremental correctness: build output must not list unchanged `.cpp` files. Count them with:
  ```powershell
  cmake --build --preset ninja-release-fast 2>&1 | Select-String '\.(cpp|c)\s*$'
  ```
- Ninja prints nothing for up-to-date targets and relinks only when inputs changed. MSBuild (legacy tree) relinks **all** targets on every invocation even when nothing changed — prefer the Ninja tree for development.
- Slow-build triage order: (1) did something reconfigure? (2) did the compiler hash change? (3) which files actually recompiled (command above)? (4) ninja `-d explain` on the Ninja tree shows why a target is out of date.

## Measured results (this machine, 2026-12-04)

See `agent-docs/EXECUTION-LOG.md` for the full evidence table. All numbers measured fresh on the real environment (wall-clock, `Measure-Command`):

| Scenario (FAST = target `robo3t` only, Release) | Legacy VS tree (before) | Ninja tree (after) | Improvement |
|---|---|---|---|
| Full build (all targets) | no historical baseline recorded (old MSBuild logs contain no timing); observed ≈ 11 min for a full rebuild during preset transition | **139.7 s**, exit 0 | ≈ 4-5× |
| No-change incremental (all targets) | 6.4 s legacy cmd / 3.8 s preset, 0 compiles but **9 relinks every time** | **0.6 s, 0 steps** (nothing reruns) | 6-10× + no relinks |
| Change 1 `.cpp` (ShellAdapter.cpp) | 14.2 s, 1 compile | **11.3 s**, 4 steps: 1 compile + moc-check + lib archive + exe link | ~1.3× |
| Change 1 wide header (Result.h, shared by all adapters) | 217 s, 33 compiles | **48.6 s**, 37 steps | **4.5×** (true 16-way file parallelism) |
| Configure | 31.9 s (incl. vcpkg check; first run regenerated project files) | **24.9 s** (incl. vcpkg check) | — |
| Dependency reuse on configure | `All requested packages are currently installed.` — 0 installs | same — verified | reuse confirmed |
| Unit tests (CTest) | 2/2 passed | 2/2 passed | parity |
| Install staging (`--target install`) | **broken before this work** (rules referenced OpenSSL 1.1 / Qt WebEngine files absent from the vcpkg stack) | **works** after fixes, 0.7-10 s | repaired |
| FULL via `build-workflow.ps1` | n/a | **exit 0** end-to-end | verified |

Notes on the legacy numbers:
- MSBuild relinks all 9 targets on every no-change invocation (3.8-6.4 s of pure relinking); Ninja does not relink up-to-date targets.
- The 33-TU / 217 s header case is dominated by per-project serial compilation inside `robo3t.vcxproj` (no `/MP`); adding `/MP` would change compile flags and invalidate the existing tree, so it was deliberately not done.
- The first `cmake --preset vs2022-release` reconfigure regenerated `.vcxproj` files (CMake 3.31 vs the CMake that generated them earlier), which triggered a one-time full rebuild of both configurations. This is a transition cost only; afterwards 0 compiles were needed (verified: 4.1 s / 0 compiles).

### Install-rule repairs (required for FULL / packaging on the vcpkg stack)

The install rules dated from the legacy Qt-SDK + OpenSSL 1.1 era and failed on the vcpkg stack. Fixed in build configuration only (no application code changed):
- `cmake/RobomongoInstall.cmake`: Windows OpenSSL rule now globs the actual OpenSSL runtime DLLs from `${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin` (`libssl-3-x64.dll`, `libcrypto-3-x64.dll`), falling back to the legacy 1.1 names when the vcpkg tree is absent. (vcpkg's config-mode `find_package(OpenSSL)` does not set `OpenSSL_VERSION`, so the check is file-based.)
- `cmake/RobomongoInstallQt.cmake`: `install_qt_lib()` skips Qt modules whose DLL is not present in the runtime (Qt WebEngine/Quick/Qml are absent from qt5-base).
- `cmake/RobomongoInstall.cmake`: Qt resources dir + WebEngine/ANGLE DLL installs are guarded by `EXISTS` checks.

## Rules recap (binding, from AGENTS.md)

- FAST is the default; escalate to NORMAL when crossing components, FULL only at milestones.
- Never clean-first, never delete build dirs or caches as routine.
- Max two retries of a failing build command before root-cause investigation.
- Record every optimization claim with measurements.
