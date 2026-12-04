# build-scripts — Robo 3T build workflow

Build optimization and verification levels are defined in `AGENTS.md`
("Build Optimization and Execution Rules") and documented in detail in
`agent-docs/13-BUILD-WORKFLOW.md`. Read those first.

## Primary entry point

```powershell
.\build-scripts\build-workflow.ps1                          # FAST build (Ninja Release, robo3t target)
.\build-scripts\build-workflow.ps1 -Level NORMAL            # incremental all targets + unit tests
.\build-scripts\build-workflow.ps1 -Level FULL              # configure + all targets + tests + install staging
.\build-scripts\build-workflow.ps1 -Preset vs2022-release   # same levels on the legacy VS tree
.\build-scripts\build-workflow.ps1 -Target robomongo_adapters
.\build-scripts\build-workflow.ps1 -Configure               # force reconfigure (after manifest/CMake changes)
```

The script prints `[timing]` lines for every step and never cleans, never
deletes build directories, and never reinstalls dependencies.

## Raw CMake preset commands

```powershell
cmake --list-presets            # configure presets
cmake --preset ninja-release    # configure (only when needed)
cmake --build --preset ninja-release-fast    # FAST: robo3t target only
cmake --build --preset ninja-release-adapters# FAST: adapters library only
cmake --build --preset ninja-release-tests   # FAST: unit-test binary only
cmake --build --preset ninja-release-all     # NORMAL: all targets
ctest --preset ninja-release                 # unit tests
```

`vs2022-release*` presets target the preserved legacy tree in
`D:\dev\robomongo-build` (Visual Studio generator). Build presets for that
tree pin `configuration: Release` — without it MSBuild defaults to Debug.

## MSVC environment (important)

- The Ninja generator requires `cl.exe` on `PATH`: run
  `setup-msvc.ps1` first (`build-workflow.ps1` does this automatically).
- The environment MUST come from the **BuildTools** instance
  (`-VsRoot "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"`,
  MSVC 14.38.33130). That is the compiler hash recorded in the shared vcpkg
  install tree. Using the Community instance (MSVC 14.39) would make vcpkg
  rebuild all ~186 dependencies from source. `build-workflow.ps1` pins this
  automatically.

## Legacy scripts

`..\bin\` contains the historical Robo 3T scripts (VS 2017 era). They are
retained for reference but are superseded by the presets above.
