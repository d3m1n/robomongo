# PAUSE-STATE.md — Robo 3T Modernization Project

**Date:** 2026-12-04 (evening)
**Branch:** `checkpoint/modernization-phase-2`
**Status:** RESUMED by user request — GUI launch blocker RESOLVED (see below); release-candidate locally validated
**Working tree:** all work committed on `checkpoint/modernization-phase-2`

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

### BLOCKER RESOLVED (2026-12-04 evening session, resumed by user request)

Both root causes found and fixed:

**#1 (package incomplete)** — `double-conversion.dll` / `pcre2-16.dll` (Qt5Core
imports) were missing from the CPack ZIP: the install tree contained them as
02.12-era legacy files ("Up-to-date" staging never refreshed), masking the
whitelist gap; the package (clean staging) exposed it. Fix: added both to
`_VCPKG_RUNTIME_DLLS`. Gate: `verify-install-closure.ps1` (recursive dumpbin
walk, 44 binaries) — CLOSURE OK; ZIP now contains both DLLs (69 entries).

**#2 (startup access violation, ALWAYS present — never a regression)** —
0xC0000005 at main.cpp:58 inside TransportLayerASIO setup/start. Symbolized
with a one-off /Zi build (diag PDB, reverted after): the service_context
compat shim's NON-template `getTransportLayer()` did
`static_cast<TransportLayer*>(_tl.get())` on a type-erased `void*` whose
object (stub `TransportLayerASIO`, no vtable) cannot be cast to that
interface — virtual call through garbage vptr. Root-cause fix: removed the
UB overload (misuse is now a compile error); main.cpp uses the typed
template getter. Recording the correction: the earlier "app starts, alive
6 s" claims were WER-suspension/dll-dialog artifacts — the GUI never started
in this branch until tonight's fix.

**Launch evidence (window handle verified, not just process-alive):**
- build-tree exe: ALIVE 10 s, visible window present
- first-run with empty APPDATA: ALIVE, EULA window (config is written after
  EULA acceptance by design)
- final ZIP extracted to clean dir, PATH = package dir ONLY (no vcpkg,
  no Node), fresh APPDATA: ALIVE 12 s, visible window, clean exit on stop
- smoke sanity on final build: ALL PASS on MongoDB 4.2 (exit 0)
- RC artifacts regenerated: Robo3T-2.0.0-win64.zip 39.2 MB, checksums in
  release/rc/SHA256SUMS.txt

Still external: full clean Windows 10/11 VM pass (task 21), GitHub CI run
(NSIS job), human exploratory testing (task 25), Draft Release (task 28).

---

## Validation commands (unchanged)

```powershell
. .\build-scripts\setup-msvc.ps1 -VsRoot "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
.\build-scripts\build-workflow.ps1 -Level FULL        # build + tests + install staging
.\build-scripts\run-dev.ps1                           # staged-tree sanity checks + launch
ctest --preset ninja-release                          # unit tests (2/2)
.\build-scripts\build-shell-smoke.ps1 -Uri mongodb://127.0.0.1:27142
```
