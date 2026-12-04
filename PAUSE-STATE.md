# PAUSE-STATE.md — Robo 3T Modernization Project

**Date:** 2026-12-04 (evening)
**Branch:** `checkpoint/modernization-phase-2`
**Status:** PAUSED by explicit user request («завиксируй все изменения и вставай на паузу прямо сейчас»)
**Working tree:** clean, all work committed through `3d265ae4`

---

## Where the project stands

### Done and verified (commits this day)

| Commit | Content |
|---|---|
| `0b98b4cf` | Task 17 (Phase 4 COMPLETE): ShellAdapter cancellation/error-handling/startup hardening; review APPROVE + fixes; smoke ALL PASS on MongoDB 4.2/5.0/6.0/7.0/8.0/9.0 |
| `0861ed27` | Task 23: SBOM (SPDX 2.3) + THIRD-PARTY-NOTICES + packages.txt; 206 packages, 202 licenses identified, 4 honest NOASSERTION; CI + install integration |
| `25c04304` | Critical: CPackConfig was unparseable (`"C:\"` quote escape) — CPack had NEVER worked; Task 19 claim corrected |
| `e463c66d` | Install rules: vcpkg runtime DLL closure (14 DLLs) + bridge/bridge.js into package |
| `e8aa8f7d` | Task 22: branding centralized in BrandConfig (Robo3T-2.0.0-win64.zip, publisher, copyright year) |
| `3d265ae4` | run-dev.ps1 launcher + docs |

### BLOCKER found at first real GUI launch (resume point)

The modernized GUI was **never launched before today**. First launch attempts failed:

1. **Confirmed root cause #1 (user screenshots):** `robo3t.exe - System Error: double-conversion.dll was not found` and `pcre2-16.dll was not found`. These are **Qt5Core.dll** imports that the install DLL whitelist missed (closure analysis covered robo3t.exe, Qt5Gui, driver DLLs — but not Qt5Core's own dependents).
   `dumpbin /dependents Qt5Core.dll` → needs: `libz.dll` (already staged), **`double-conversion.dll` (MISSING)**, **`pcre2-16.dll` (MISSING)**, plus system DLLs.
2. **Possible root cause #2 (separate, unconfirmed):** Windows Event Log recorded **0xC0000005** (access violation) inside robo3t.exe at offset 0x10458 (install-tree build 0x6b12d560, 18:06) and at 0x9d88 (older VS-tree build, 17:51). These may be either the same load failure manifesting differently or a genuine early crash — **must be re-tested after fixing #1**. Entry point RVA is 0x179708, so 0x10458 is not CRT startup.
3. **Overclaim corrected:** the subagent session's "E2E proof — app starts (alive 6 s, 29.6 MB)" actually matched the DLL error dialog, not a working GUI (no window handle was ever observed). Do not treat Task 21/25 acceptance as having any GUI evidence.

### EXACT resume steps

1. Add to `_VCPKG_RUNTIME_DLLS` in `cmake/RobomongoInstall.cmake`: `double-conversion.dll`, `pcre2-16.dll`.
2. Build a **recursive** closure verifier (dumpbin /dependents walk over every staged DLL incl. Qt5* and plugin dirs) — the one-shot whitelist approach proved fragile; run it as the acceptance gate for staging/CPack.
3. Re-run install staging; launch via `build-scripts\run-dev.ps1`; if it still fails with 0xC0000005, debug: WinDbg was installed via winget (`Microsoft.WinDbg` 1.2612.1001.0) but `cdb.exe` was not located in WindowsApps — locate the package dir (or install Windows SDK Debugging Tools feature) and symbolicate offset 0x10458; no PDB is generated for robo3t.exe today (add `/Zi` + `/MAP` or `CMAKE_EXE_LINKER_FLAGS` for a diagnostic build if needed).
4. Record real GUI evidence (window handle, screenshot) before updating any «starts» claims.

### Quick manual workaround for the user (optional, untested by the agent)

```powershell
copy "D:\dev\robomongo-build\vcpkg_installed\x64-windows\bin\double-conversion.dll" D:\MyProjects\robo3t-build-ninja\install\
copy "D:\dev\robomongo-build\vcpkg_installed\x64-windows\bin\pcre2-16.dll" D:\MyProjects\robo3t-build-ninja\install\
D:\MyProjects\robo3t-build-ninja\install\robo3t.exe
```
If the GUI opens — the crash list shrinks to root cause #2; if it still crashes, #2 is real and needs the debugger path.

### Interrupted / background state

- `winget install Microsoft.WinDbg` — completed successfully after pause began; `cdb.exe` not yet located.
- A recursive import-closure background check (shell `sh_24191bfba001NOInEhB7QNckjP`) never delivered its result — superseded by the resume steps above.
- Dev MongoDB containers (`rmg-smoke-42/50/60/70/80/90`, ports 27142–27190) were up.

---

## Validation commands (unchanged)

```powershell
. .\build-scripts\setup-msvc.ps1 -VsRoot "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
.\build-scripts\build-workflow.ps1 -Level FULL        # build + tests + install staging
.\build-scripts\run-dev.ps1                           # staged-tree sanity checks + launch
ctest --preset ninja-release                          # unit tests (2/2)
.\build-scripts\build-shell-smoke.ps1 -Uri mongodb://127.0.0.1:27142
```
