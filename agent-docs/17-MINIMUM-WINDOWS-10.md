# 17 — Minimum Windows 10 Version Determination

**Task:** #35 (Technical Debt / Infrastructure)
**Date:** 2026-12-05
**Scope:** determine the minimum Windows 10 x64 version for the modernized build from
verifiable local evidence; list what still requires real-VM confirmation (external to this
workstation). ISO testing itself remains the external remainder of #35.

---

## 1. Evidence collected locally (2026-12-05, build `8514a9ce` + uncommitted logging tree)

| # | Check | Command / source | Result |
|---|---|---|---|
| 1 | PE subsystem version, all shipped binaries | `dumpbin /headers` on robo3t.exe, Qt5Core.dll, mongocxx1-v1-rhi-md.dll, libssh2.dll | **6.00** (Vista nominal floor — not restrictive) |
| 2 | WINVER/_WIN32_WINNT overrides | grep CMakeLists.txt tree | **none** — toolchain defaults (Win10 SDK 10.0.22621 headers) |
| 3 | Bundled ICU version | `install/icudt79.dll, icuin79.dll, icuuc79.dll` | **ICU 79** — ICU ≥ 74 officially requires **Windows 10** (hard floor from a shipped dependency) |
| 4 | Qt | vcpkg manifest → qt5-base 5.15.19 | Qt 5.15: Windows 10 is the officially supported target (Win7 was best-effort, EOL) |
| 5 | OpenSSL | vcpkg override 3.6.5 | OpenSSL 3.x: Windows 10+ recommended/tested |
| 6 | MongoDB drivers | mongo-c-driver 2.5.10, mongo-cxx-driver 4.4.0 (overrides) | recent driver majors target Windows 10 / Server 2016+ |
| 7 | MSVC runtime | msvcp140/vcruntime140/…140_1, concrt140 staged | VC 2015–2022 redistributable supports Windows 7 SP1+ — **does not lower the bar** set by items 3-4 |
| 8 | App manifest / supportedOS GUIDs | `install/windows/winres.rc.in` | **absent** — exe carries no declared-compatibility manifest (runs under OS default heuristics); adding one is a small recommended improvement, not done in this task |
| 9 | Shell subsystem dependency (external) | mongosh via Node.js ≥ 18 (user-provided, not shipped) | Node 18+ requires **Windows 10+** |
| 10 | Win32 APIs newly used by the modernization | AttachConsole, OutputDebugString, DPAPI, CreateFileW, SetConsoleOutputCP | all available since Windows XP/Vista — not restrictive |

## 2. Determination

**Minimum supported version: Windows 10 x64.**

- The binding constraints are the bundled **ICU 79** (Windows 10+) and the
  **Qt 5.15 / OpenSSL 3 / mongo driver** support statements — everything else (subsystem
  6.00, VC runtime, app APIs) is less restrictive.
- Practical recommendation: **Windows 10 1809 (October 2018 Update) x64 or newer, and
  Windows 11 x64**. Early Win10 builds (1507–1709) are unsupported by ICU 79's own policy
  and receive no Microsoft servicing.
- Windows 7/8.x: unsupported — do not advertise or test.

## 3. What still requires real-VM confirmation (external remainder of #35)

1. Boot + install (NSIS when CI-built, or ZIP) on a clean Windows 10 1809-class image.
2. Launch, connect to MongoDB 4.2 and 9.0, run a script, browse collections (per
   `16-MANUAL-TEST-PLAN.md` scenarios A–C).
3. Confirm no missing-API/UCRT dialogs (the closure gate `verify-install-closure.ps1`
   proves intra-package imports, not OS API presence — mitigated by item 10 above).

## 4. Recommended (small, deferred) improvement

Add an embedded application manifest to `winres.rc.in` declaring `supportedOS` GUIDs for
Windows 8.1/10 (standard Windows compatibility declarations). Not implemented in this task
(= analysis only); standard practice, low risk.

---

**Verification note:** every claim above maps to a local command or file cited in the table.
Live OS-version testing remains the external remainder of task #35.
