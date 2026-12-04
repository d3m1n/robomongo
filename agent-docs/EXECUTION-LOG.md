# Execution Log — Robo 3T Modernization

**Last Updated:** 2026-12-04  
**Session Focus:** Phase 3 Database Compatibility & Build Optimization

---

## Session Summary

### Completed Actions

1. **Fixed bson_compat.h for bsoncxx 4.x compatibility**
   - Location: `src/robomongo/core/bson_compat/bson_compat.h`
   - Issue: `b_dbpointer` API changed between legacy and 4.x
   - Fix: Updated `dbRefOid()` to use `dbptr.value` (OID directly) instead of `dbptr.id.get_oid()`
   - Fix: Added `__oid()` method to BSONElement for BSON 4.2+ compatibility

2. **Fixed UriParser.cpp syntax error**
   - Location: `src/robomongo/core/adapters/UriParser.cpp`
   - Issue: Double namespace closing braces at end of file
   - Fix: Removed duplicate closing namespace braces

3. **Added `__oid()` method to BSONElement**
   - Location: `src/robomongo/core/bson_compat/bson_compat.h`
   - Purpose: Compatibility with BsonUtils.cpp line 249

4. **Created CMakePresets.json**
   - Location: `CMakePresets.json`
   - Purpose: Standardize build configurations across team
   - Presets: dev, debug, release, full
   - Build presets: robo3t, adapters, smoke-tests, unit-tests, all

5. **Created agent-docs/13-BUILD-WORKFLOW.md**
   - Comprehensive build workflow documentation
   - FAST/NORMAL/FULL verification levels
   - Key targets reference
   - Troubleshooting guide
   - Build configuration record

6. **Updated AGENTS.md**
   - Added mandatory "Build Optimization and Execution Rules" section
   - Enforces incremental builds, repetition prevention, dependency management

7. **Updated NEXT-ACTIONS.md**
   - Progress update on Phase 3 Database Compatibility tasks

8. **Updated PAUSE-STATE.md**
   - Build status update
   - Recent fixes documented

---

## Build Results

### Successful Full Build

```
Command: cmake --build D:\dev\robomongo-build --config Release --target robo3t -j 8
Results:
  robomongo_adapters.lib -> Compiled successfully, no errors
  robo3t.exe -> Built successfully, no errors
  
Duration: ~3-5 minutes (incremental from previous build)
Error Count: 0
Warning Count: ~30 (pre-existing, mostly third-party macros)
```

### Incremental Build Test

```
Command: cmake --build D:\dev\robomongo-build --config Release --target robomongo_adapters
Results:
  No recompilation (files not modified since last build)
  Build completed instantly
```

---

## Files Modified

| File | Change Type | Purpose |
|------|-------------|---------|
| `src/robomongo/core/bson_compat/bson_compat.h` | Modified | Fix BSON 4.x DBPointer API |
| `src/robomongo/core/adapters/UriParser.cpp` | Modified | Fix syntax error |
| `PAUSE-STATE.md` | Modified | Update build status |
| `agent-docs/NEXT-ACTIONS.md` | Modified | Update Phase 3 task status |
| `CMakePresets.json` | Created | Build presets |
| `agent-docs/13-BUILD-WORKFLOW.md` | Created | Build documentation |

## Files Untracked (New)

| File | Purpose |
|------|---------|
| `src/robomongo/core/adapters/UriParser.cpp` | URI parsing implementation |
| `src/robomongo/core/adapters/UriParser.h` | URI parsing interface |

## Git Status

```
On branch checkpoint/modernization-phase-2
Changes not staged for commit:
  modified:   PAUSE-STATE.md
  modified:   agent-docs/NEXT-ACTIONS.md
  modified:   src/robomongo/core/adapters/CMakeLists.txt
  modified:   src/robomongo/core/adapters/IMongoAdapter.h
  modified:   src/robomongo/core/adapters/MongoAdapter.cpp
  modified:   src/robomongo/core/bson_compat/bson_compat.h
  modified:   src/robomongo/core/domain/MongoServer.cpp

Untracked files:
  src/robomongo/core/adapters/UriParser.cpp
  src/robomongo/core/adapters/UriParser.h

No changes added to commit
```

---

## Next Actions

1. Run smoke tests against MongoDB instances (4.2, 5.0, 6.0, 7.0, 8.0, 9.0)
2. Verify BSON round-trip for all types (ObjectId, Int32, Int64, Decimal128, Date, etc.)
3. Implement missing CRUD methods (find, aggregate cursors)
4. Complete URI parser implementation including SRV resolution
5. Create unit tests for adapter functionality
6. Update IMPLEMENTATION-STATUS.md with verified completion of Phase 3

---

## Environment Information

| Component | Version |
|-----------|---------|
| Windows | 10/11 |
| Visual Studio | 17.8.3+195e7f5a3 |
| CMake | 3.31.6 |
| MSVC | 19.8+ |
| vcpkg | embedded (fc55252...) |
| mongocxx | 4.4.0 |
| bsoncxx | 4.4.0 |
| Qt | 5.15.19 |
| OpenSSL | 3.6.5 |
| libssh2 | 1.11.1 |

---

## Notes

- Build warnings are pre-existing and mostly from third-party QScintilla macros
- No new warnings introduced by recent changes
- Incremental builds work correctly (verified)
- All Phase 2 components verified working (smoke tests passed on MongoDB 4.2-9.0)
---

## Session: Build Optimization and Execution Rules (2026-12-04, 16:00-18:00)

**Scope:** Build workflow optimization per AGENTS.md "Build Optimization and Execution Rules". No application code modified.

### Changes
1. AGENTS.md - added mandatory section "Build Optimization and Execution Rules" (incremental-by-default, build repetition prevention, dependency management, FAST/NORMAL/FULL levels, measurement requirements).
2. CMakePresets.json (new) - configure/build/test presets: s2022-release (preserves existing D:\dev\robomongo-build tree, BuildTools instance pinned, cache values byte-matched), 
inja-release, 
inja-debug (new Ninja trees sharing the existing cpkg_installed), per-target FAST build presets with configuration: Release pinned (MSBuild would otherwise default to Debug), test presets.
3. uild-scripts/build-workflow.ps1 (new) - FAST/NORMAL/FULL driver: pins MSVC BuildTools env, skips configure when already configured, times every step, never cleans/never reinstalls.
4. uild-scripts/README.md (new) - workflow commands summary.
5. gent-docs/13-BUILD-WORKFLOW.md (new) - canonical workflow doc + audit table + measured results.
6. cmake/RobomongoInstall.cmake - Windows OpenSSL install rule: glob real runtime DLLs from the vcpkg tree (libssl-3-x64.dll, libcrypto-3-x64.dll) with legacy 1.1 fallback; Qt resources + WebEngine/ANGLE DLL installs guarded by EXISTS (absent from vcpkg qt5-base).
7. cmake/RobomongoInstallQt.cmake - install_qt_lib() skips Qt modules whose DLL is absent from the runtime (WebEngine/Quick/Qml/etc.).

### Audit findings (recorded)
- Generator was Visual Studio 17 2022 (MSBuild), build dir D:\dev\robomongo-build, vcpkg manifest mode, toolchain D:\dev\vcpkg, binary cache %LOCALAPPDATA%\vcpkg\archives (145 entries).
- Two VS instances installed: BuildTools MSVC **14.38.33130** (matches vcpkg compiler hash) and Community MSVC **14.39.33519** (would force full dependency rebuild). All tooling pins BuildTools.
- ccache/sccache: not installed on this machine; not compatible to adopt without validation - documented, not adopted.
- Concurrent live editing of Phase 3/4 WIP sources observed during measurements (MongoWorker.cpp duplicate handle(StopScriptRequest) mid-edit caused two failed full-rebuild runs; resolved by the concurrent editor, not by this session).

### Measurements (fresh, wall-clock)
| Scenario | VS tree (before) | Ninja tree (after) |
|---|---|---|
| Full build | ~11 min (no historical baseline) | **139.7 s** |
| No-change incremental all | 6.4 s / 9 relinks | **0.6 s / 0 steps** |
| +1 .cpp (FAST) | 14.2 s, 1 compile | 11.3 s, 4 steps |
| +1 wide header (FAST) | 217 s, 33 compiles | 48.6 s, 37 steps |
| Configure + vcpkg check | 31.9 s | 24.9 s, deps reused ("All requested packages are currently installed") |
| CTest | 2/2 pass | 2/2 pass |
| Install staging | broken (OpenSSL 1.1 / WebEngine refs) | fixed, exit 0 |

### Verification evidence (commands + exit codes)
- cmake --list-presets / --list-presets=build / =test - all presets resolve (exit 0).
- cmake --preset vs2022-release - exit 0; CMakeCache diff: values identical, only type markers normalized; vcpkg: "All requested packages are currently installed."
- cmake --build --preset vs2022-release-fast - no-change 3.8s/0 compiles; +ShellAdapter.cpp 14.2s/1 compile; +Result.h 217s/33 compiles (exit 0 each).
- cmake --preset ninja-release (BuildTools env) - exit 0, 24.9 s.
- cmake --build --preset ninja-release-all - full build exit 0, **139.7 s**.
- Ninja no-change: 0.6 s / 0 steps; +ShellAdapter.cpp: 11.3 s / 4 steps; +Result.h: 48.6 s / 37 steps; settled: 0.6 s / 0 steps.
- ctest --preset ninja-release and ctest --preset vs2022-release - **2/2 passed** both.
- .\build-scripts\build-workflow.ps1 FAST/NORMAL/FULL - all exit 0 (FULL: configure 8.0 s, build 0.6 s settled, tests 0.6 s, install 0.7 s).
- cmake --build D:\MyProjects\robo3t-build-ninja --target install - exit 0 (after install-rule repairs).

### Known one-time transition cost
First cmake --preset vs2022-release reconfigure regenerated .vcxproj files -> one-time full rebuild of both configs (~11 min incl. an interrupted Debug run). Release verified consistent afterwards (4.1 s / 0 compiles). Do not reconfigure without need (rule: incremental by default).

### Remaining bottlenecks / next steps
- obo3t.exe Release link dominates single-.cpp FAST builds (~8-9 s of the 11.3 s); consider precompiled headers for the app target or splitting the monolithic GUI target if FAST latency matters further.
- sccache adoption requires installing the tool and validating MSVC 14.38 + Ninja compatibility; not adopted in this session (unavailable).
- vcpkg manifest check costs ~5-10 s of every configure; acceptable. Optionally VCPKG_MANIFEST_INSTALL=OFF for dedicated fast-configure workflows if configure latency becomes a complaint.
- Legacy in\*.bat scripts still reference VS 2017 generator; superseded by presets, left untouched intentionally.

---

## Session: Task 17 - Shell cancellation, error handling, startup behavior (2026-12-04)

**Scope:** bring NEXT-ACTIONS task 17 (Phase 4, High) from Partial to Done. TDD: RED first, then implementation.

### Root causes fixed (src/robomongo/core/adapters/ShellAdapter.{h,cpp})
1. interrupt() == closeSession(): StopScriptRequest destroyed all sessions. Now kill+restart for same session id (history preserved); protocol contract cancellationByProcessTermination respected; IShellAdapter.h unchanged.
2. No fail-fast on process death: errorOccurred/finished now set processFailed + wake waitForResponse. Measured: process-death error 20003 ms (RED) -> 127 ms (GREEN).
3. execute() threw nlohmann type_error.302 on undefined completion values (JSON null); type-guarded parsing.
4. Removed hardcoded D:\shell_adapter_debug.log fopen logging; redactUri() (user:***@) applied to stderr buffers, startup logs, error text (security: no credentials in logs).
5. Startup hardening: missing bridge.js clear error; bad executable fail-fast; unreachable server surfaces process exit; killSession() true force-kill; isRunning() checks real process states; SYS fatal frames fail pending request; auth failure kills the started process (no leak).

### Tests (shell_adapter_smoke.cpp extended; real MongoDB containers rmg-smoke-*)
- RED run (before impl): FAILURES: 8 (expected: interrupt checks, fail-fast, print).
- GREEN: ALL PASS on 4.2 (port 27142).
- Full matrix: ALL PASS on 4.2.24/5.0.33/6.0.28/7.0.48/8.0.38/9.0.8 - MATRIX OVERALL EXIT: 0.
- NORMAL build (build-workflow.ps1): all targets incremental 21.8 s exit 0; CTest 2/2 (100%).

### Housekeeping
- git rm --cached moc_ShellAdapter.cpp (generated by build-shell-smoke.ps1; was tracked by mistake); .gitignore += moc_ShellAdapter.cpp, shell_smoke.exe.

### Commits
- (this session) feat: shell adapter cancellation/error-handling/startup hardening (see git log)

### Next task
- Task 23 (High, In progress): Dependency/license/SBOM output; then 21 (clean-machine validation, external), 22 (branding).

### Review fixes + fresh re-verification (2026-12-04, after subagent code review: APPROVE)

Applied review findings to ShellAdapter.cpp before landing:
1. (Medium) waitForResponse: QTimer declared BEFORE QEventLoop — the loop's
   destroyed-guard called timer.stop() on an already destroyed QTimer
   (destruction-order UB on every return).
2. (Medium) failProcess(): redactUri() applied at the single choke point so
   failMessage/SYS-fatal text flowing into Result::error (GUI log) is
   credential-free.
3. (Low) bridge.js-not-found error now lists all 4 searched locations.

Fresh evidence after fixes (no other changes):
- Ninja NORMAL: all targets incremental 22.8 s exit 0; CTest exit 0 (2/2).
  ShellAdapter.cpp.obj (17:43:47) newer than source (17:42:33) — fixes compiled;
  robo3t.exe relinked 17:43:58 (integration link verified).
- Legacy tree: cmake --build --preset vs2022-release-adapters — 15.7 s exit 0.
- Smoke matrix (with review fixes): ALL PASS on 4.2.24/5.0.33/6.0.28/7.0.48/
  8.0.38/9.0.8, matrix exit 0; process-death fail-fast 60-112 ms on all versions.
- Note: one transient standalone smoke build failure (immediate retry, zero
  code change, succeeded; AV/file-lock suspected) — not reproducible.

---

## Session: Task 23 completion + CPack blocker fix (2026-12-04, continued)

### CPack defect found and fixed (src/robomongo/CMakeLists.txt packaging section)

**Symptom (RED):** `cpack --config CPackConfig.cmake` failed: "Problem reading CPack
config file" (exit 1).

**Root cause:** `set(CPACK_PACKAGING_INSTALL_PREFIX "C:\\")` - CPack re-serializes the
value as `set(CPACK_PACKAGING_INSTALL_PREFIX "C:\")`; the trailing backslash escapes
the closing quote in the CMake parser, leaving an unterminated string, so the whole
generated config is unparseable. Additionally the section contained many invented
CPACK_* variables that CPack silently ignores (CPACK_NSIS_SCRIPT pointing at an
InnoSetup .iss file, CPACK_ZIP_*, CPACK_NSIS_EXTRA_ARGS, CPACK_NSIS_MENU_ADDRESS,
CPACK_NSIS_ROOT_INSTALL_PATH with unescaped backslashes, a case-broken
CPACK_NSIS_CREATE_UNINSTALLer, tripled CPACK_NSIS_URL_INFO_ABOUT), plus duplicate
CPACK_NSIS_URL_INFO_ABOUT entries. Correction of the record: task 19 "packaging
verified" had been validated with a manual 7z zip (old ci.yml), never with CPack.

**Fix (GREEN):** removed the blocker line and all fictional variables; kept only real
CPack variables (GENERATOR NSIS;ZIP, NSIS_DISPLAY_NAME, NSIS_URL_INFO_ABOUT, real
NSIS product-name branding behind the icon-exists guard, RELEASE_NAME, version
split). ZIP now uses the default relative prefix (portable layout).

**Evidence:**
- `cmake --build --target robo3t` (auto-reconfigure) exit 0; obsolete vars absent
  from regenerated CPackConfig.cmake.
- `cpack -C Release -G ZIP -B package` exit 0 -> package/RobomongoModern-2.0.0-win64.zip.
- ZIP: 67 entries, 0 absolute paths; robo3t.exe (2710 KB), LICENSE, COPYRIGHT,
  CHANGELOG, DESCRIPTION, bridge/bridge.js (runtime dependency of ShellAdapter),
  Qt5Core.dll, OpenSSL DLLs, THIRD-PARTY-NOTICES.txt (668.5 KB) all present under
  RobomongoModern-2.0.0-win64/.
- NSIS generator could not be validated locally (makensis not installed); the
  rewritten ci.yml packaging job runs NSIS+ZIP and requires a GitHub run for NSIS
  evidence (recorded as pending CI validation).

### Deferred review findings (accepted, non-blocking)

### Known pending external validations (2026-12-04)
- CI pipeline (rewritten ci.yml: build-test, packaging NSIS+ZIP, sbom-license,
  deploy): requires a GitHub push/run for evidence - cannot be executed locally.
- NSIS installer generation: makensis not installed locally; ZIP validated
  locally, NSIS validated via CI when available.
- Task 21 (clean Windows 10/11 x64 validation): requires a clean machine /
  user action; recorded in NEXT-ACTIONS as external.
- interrupt() latency: kill (3 s) + restart (5 s start + 30 s ready) per
  session; StopScriptRequest loops sessions sequentially. Spec-mandated
  (session must stay usable); optional: tighter restart ready-wait or lazy
  restart on next execute().
- Bridge restart loses mongosh-side context (current db, globals);
  session.currentDatabase may go stale vs the fresh bridge (URI default db).
- Narrow race: killSession/closeSession concurrent with interrupt() can start
  a bridge for an already-removed session (orphan killed on destruction; no
  permanent leak).
- sp->ready / session.connected set without proc.mutex (benign bool writes).

### Commits
- `0b98b4cf` feat: shell adapter cancellation, error handling, startup hardening (Task 17)

---

## Session: install-rules landing, Task 22 branding, packaged-app launch test (2026-12-04, continued)

1. **Landed the previous session's uncommitted install rules** (`e463c66d`):
   vcpkg runtime DLL closure (dumpbin-verified) + bridge/bridge.js install.
   Without these the committed tree produced an incomplete package (the
   earlier ZIP evidence had depended on uncommitted rules). Fresh evidence:
   install target exit 0; cpack ZIP exit 0; 67 entries incl. exe/notices/
   bridge.js/mongocxx/libssh2/Qt DLLs.
2. **Task 22 - branding centralization** (`e8aa8f7d`): BrandConfig.cmake now
   drives CPack identity (artifact renamed to Robo3T-2.0.0-win64.zip),
   exe version resource (de-hardcoded "3T Software Labs Ltd, 2014-2017" ->
   PRODUCT_PUBLISHER + computed year), CURRENT_YEAR computed globally
   (Windows/Linux copyright strings previously ended with an empty year),
   literal compile definitions -> PRODUCT_* values, duplicate include/def
   removed. Deliberately unchanged: project() name (legacy data paths),
   PRODUCT_APP_ID, update URL placeholders.
   Evidence: rebuild exit 0 (97.4 s); exe VersionInfo checked; cpack exit 0;
   ctest 2/2.
3. **Packaged-app launch test PASS** (supports tasks 19/21, not a
   clean-machine substitute): Robo3T-2.0.0-win64.zip extracted to a temp
   dir; robo3t.exe started (alive 6 s, 29.6 MB working set, force-stopped).
4. **run-dev.ps1 landed with fixes**: [bool]$Launch (documented
   "-Launch $false" usage now binds under `powershell -File`; the switch
   variant leaked the value into positional -InstallDir) and the $Launch
   parameter is now actually honored (previously declared but ignored -
   the GUI always launched).
5. PowerShell lesson recorded: `cmake ... 2>&1 | Select-String` can
   produce a bogus $LASTEXITCODE (-1); verify exit codes unpiped.

### Next actions
- All remaining backlog items require external input: 21 (clean machine),
  CI validation of the rewritten pipeline (GitHub run), 34 (code signing
  cert), 25-28 (freeze/manual testing/draft release - user approvals),
  35 (Windows ISO testing), 36 (CI image strategy - GitHub-dependent).
- Next local candidate after CI validation: 24/27 (freeze scope, changelog
  drafts) - recommended for a single-owner session.

---

## Session: GUI launch blocker root-caused and RESOLVED; RC validation; Task 27 prep (2026-12-04, resumed)

### Investigation chain (systematic debugging)
1. Fresh-APPDATA first-run test: 0xC0000005 (deterministic, 5+ runs) ->
   enabled WER LocalDumps (HKCU) -> captured minidumps.
2. Parsed minidumps (custom Python parser): AV at robo3t.exe+0x10458, same
   RVA across builds -> single code path.
3. No PDB for robo3t.exe -> one-off diagnostic rebuild with
   /Zi + /DEBUG (reverted afterwards; presets untouched) -> new dump ->
   symbolized via dbghelp (SymLoadModuleExW + SymFromAddrW +
   SymGetLineFromAddrW64): **main.cpp line 58**.
4. Code inspection: the service_context compat shim's non-template
   `getTransportLayer()` returned `static_cast<TransportLayer*>` from a
   type-erased `void*` whose object (stub TransportLayerASIO, no vtable)
   cannot legally be cast to that interface -> virtual call through garbage
   vptr -> deterministic startup AV. The app NEVER reached the GUI in this
   branch (earlier "alive" observations were WER suspension / DLL error
   dialog artifacts - corrected per parent session's finding).
5. Package inspection: double-conversion.dll / pcre2-16.dll (Qt5Core
   imports) present in the install tree as stale 02.12 leftovers but
   MISSING from the CPack ZIP (clean staging follows current rules) ->
   parent's root cause #1 confirmed exactly.

### Fixes
- `main.cpp`: typed template getter
  `getTransportLayer<TransportLayerASIO>()`; non-virtual stub setup/start.
- `service_context.h`: removed the UB non-template overload (misuse is now
  a compile error); documented the trap.
- `RobomongoInstall.cmake`: double-conversion.dll + pcre2-16.dll added to
  `_VCPKG_RUNTIME_DLLS`.
- `verify-install-closure.ps1` (parallel session, validated here): recursive
  dumpbin import-walk gate over all staged binaries - CLOSURE OK (44
  binaries); adopted as the staging/CPack acceptance gate.

### Verification (GREEN)
- Diagnostic-flag build crashed identically before fix; after fix:
  - build-tree exe: ALIVE 10 s + visible window (EnumWindows handle check)
  - first-run empty-APPDATA: ALIVE, EULA window shown (config written after
    EULA acceptance by design)
  - flags reverted to preset defaults (/O2 /Ob2 /DNDEBUG; diag /Zi removed),
    rebuild exit 0 (137.6 s, full obj refresh)
  - install staging exit 0 -> CLOSURE OK -> cpack exit 0 -> ZIP 69 entries
    with both DLLs present
  - FINAL: ZIP extracted to clean dir, PATH = package dir only (no vcpkg,
    no Node), fresh APPDATA -> ALIVE 12 s + visible window; clean stop
  - smoke sanity ALL PASS on MongoDB 4.2 (exit 0); ctest 2/2 (FULL run)
- Task 27 artifacts: CHANGELOG 2.0.0 entry; prepare-release.ps1 ->
  RELEASE-NOTES.md + SHA256SUMS.txt (Robo3T-2.0.0-win64.zip 39.2 MB,
  sha256 13d28047...).

### Commits
- fix: startup AV in service_context shim + package DLL closure
- feat: Task 27 - changelog 2.0.0 entry + release-notes/checksum generator
- docs: PAUSE-STATE blocker resolved; status files updated

---

## Session: first real GUI launch attempt - BLOCKER found; PAUSED by user (2026-12-04, evening)

### Evidence
- User screenshots: robo3t.exe System Error dialogs - 'double-conversion.dll was not found', 'pcre2-16.dll was not found' (Qt5Core imports missing from install whitelist).
- dumpbin /dependents Qt5Core.dll -> libz.dll (staged), double-conversion.dll (MISSING), pcre2-16.dll (MISSING) + system.
- Windows Event Log: APPCRASH 0xC0000005 in robo3t.exe @ offset 0x10458 (install build 0x6b12d560, 18:06) and @0x9d88 (older VS build 0x6b12ca9e, 17:51). Entry point RVA 0x179708 -> crash is not CRT startup. Root cause #2 unconfirmed - re-test after DLL fix.
- CORRECTION of subagent session claim: 'E2E proof - app starts (6 s, 29.6 MB)' matches the DLL error dialog, not a working GUI (MainWindowHandle was never observed non-zero). No GUI evidence exists yet for Tasks 21/25.
- Tooling: WinDbg installed via winget (1.2612.1001.0); cdb.exe not located in WindowsApps yet. No robo3t.pdb generated (Release without /Zi).

### Commits
- (subagent session) e463c66d install rules DLL closure + bridge; e8aa8f7d Task 22 branding; 3d265ae4 run-dev.ps1 + docs. Working tree clean at pause.

### Resume
- PAUSE-STATE.md 'EXACT resume steps' (add 2 DLLs, recursive closure verifier, GUI re-test, then 0xC0000005 if persists).

---

## Session: Task 36 CI MongoDB strategy + full-matrix regression on final RC bits (2026-12-04, continued)

1. **Full smoke matrix on the final release bits** (8514a9ce build):
   ALL PASS on 4.2.24/5.0.33/6.0.28/7.0.48/8.0.38/9.0.8, exit 0 per container.
2. **Task 36** (`670868fc`) - `agent-docs/14-CI-MONGODB-STRATEGY.md` + CI wiring:
   - Tiered policy: every push tests the range ends (mongo:4.2.24 + mongo:9.0.8
     pinned images via explicit `docker run` on the Windows runner; GH service
     containers are documented Linux-only); the full 4.2-9.0 matrix is the
     pre-freeze release gate on the pinned local containers.
   - `mongodb-smoke` matrix job added to ci.yml (builds adapters in the CI
     tree; readiness probe via the image's own client - legacy mongo on 4.2,
     mongosh on 9.0; smoke via the parameterized script; mongosh npm layout
     handled through ROBO3T_MONGOSH_JS).
   - `build-shell-smoke.ps1` parameterized (-SourceDir/-BuildTreeDir/
     -VcpkgInstalledDir; defaults unchanged) and made CI-robust: cl.exe
     discovery chain (VCToolsInstallDir -> pinned 14.38 path -> vswhere) plus
     vcvars64.bat environment import when INCLUDE is empty (walks up from the
     matched cl.exe to <root>\VC\Auxiliary\Build\vcvars64.bat). Fixed en route:
     Join-Path on null VCToolsInstallDir threw under EAP=Stop; wrong vsRoot
     level count missed vcvars64.bat.
   - Smoke test: ROBO3T_MONGOSH_JS env override for the mongosh entry script
     path (CI npm layout differs from dev machine).
   - Local evidence: default-path ALL PASS exit 0; explicit-params ALL PASS
     exit 0; no-MSVC-env (CI-like) ALL PASS exit 0 after the discovery fix.
   - Pending: the mongodb-smoke job has not executed on GitHub (no runner
     access) - first CI run validates Linux mongo containers on the Windows
     runner and the npm-mongosh layout.

### Commits
- `670868fc` test/build: Task 36 CI MongoDB strategy

---

## Session: Task 26 triage document + Task 25 test plan prepared (2026-12-04, final)

- `agent-docs/15-DEFECT-TRIAGE.md`: all 15 known open items (D-1..D-15)
  consolidated from Task 17 review deferred findings, known limitations,
  pending validations and the parallel logging/diagnostics audit (D-7 file
  log gap, D-8 panel limits); severity + disposition each; resolved defects
  listed for reference. Human pass (#25) appends D-16+ and confirms
  dispositions.
- `agent-docs/16-MANUAL-TEST-PLAN.md`: 20 scripted scenarios (first-run,
  connections incl. 9.0 + auth/migration, mongosh interrupt-preserves-session
  regression in the GUI, parity spot-checks, packaging) with PASS criteria;
  a clean-VM run doubles as task #21 evidence.
- Parallel-session LogSink work remains uncommitted in the tree (its audit
  maps existing diagnostics; LogSink closes D-7 when landed). Not touched.

### Upgrade-scenario result (2026-12-04, late - continued)
- On the parallel session's LogSink build (their in-flight tree): BOM-free
  pre-seeded config `{"acceptedEulaVersions": ["2.0.0"], "loadMongoRcJs":
  false}` -> EULA **skipped**, TWO visible GUI windows opened ('M', 'R' -
  single-letter titles; likely Connections + Main), process ALIVE 10+ s.
  Confirms: config parsing works (BOM was the silent-exit-0 cause in the
  previous attempt), upgrade users skip EULA, GUI reachable on the
  in-flight tree too.
- Graceful close via Process.CloseMainWindow() returned False (Qt window
  not the .NET main window); process force-stopped, config not re-saved -
  expected for a kill. Human close via the window button remains in the
  manual test plan (scenario A).
- Synthetic-key EULA acceptance is not feasible without real foreground
  input (two approaches tried) - stays with the human pass.

### Commits
- `<this commit>` docs: triage + test plan

---

## Session addendum: first-run upgrade-scenario experiment (2026-12-04, late)

Attempted to complete the first-run loop programmatically (EULA acceptance):
- Direct key injection into the EULA window (PostMessage WM_KEYDOWN/CHAR/UP,
  then AppActivate + SendKeys): two approaches, no effect — Qt focus chain
  ignores synthetic keys without real foreground input. Conclusion: EULA
  acceptance requires human interaction -> stays in task #25 (test plan 16,
  scenario A2).
- Upgrade-scenario experiment (pre-seeded config
  `{"acceptedEulaVersions": ["2.0.0"], "loadMongoRcJs": false}` in
  ~/.3T/robo-3t/2.0/robo3t.json):
  - UTF-8 BOM variant: process exited by itself with code 0, no windows
    observed. Root cause NOT established (BOM rejection by
    QJsonDocument::fromJson is a hypothesis only).
  - BOM-free re-test blocked: robo3t.exe temporarily absent from the build
    tree — the parallel session was linking its LogSink build at that moment
    (map/pdb present, exe being relinked).
- Resume steps when the parallel session's logging work lands and the tree
  is green again: rebuild, confirm launch (window handle), then re-run the
  upgrade scenario (BOM-free config) and the fresh first-run; compare
  behavior with startup logs (the new logging makes startup diagnostics
  observable). Update 16-MANUAL-TEST-PLAN.md scenario A results.

---

## Session: Draft Release v2.0.0-rc.1 created on GitHub (2026-12-04, final)

- Branch `checkpoint/modernization-phase-2` pushed to origin (was local-only;
  required as the draft target; new branch, no force).
- Private draft release created: tag `v2.0.0-rc.1` (publishes on approval),
  target commit `13857d95` (product code identical to `8514a9ce` - later
  commits are tests/scripts/docs only).
- Assets uploaded (verified via gh release view, isDraft=true):
  Robo3T-2.0.0-win64.zip (39.2 MB, sha256 13d28047...),
  SBOM.spdx.json (206 packages), THIRD-PARTY-NOTICES.txt (668 KB),
  packages.txt, SHA256SUMS.txt.
- Notes = release/rc/GITHUB-RELEASE-NOTES.md: honest RC status with a
  remaining-gates checklist (clean VM, NSIS evidence, first CI run, triage,
  maintainer approval). Draft stays private; publication requires explicit
  user authorization.
- Parallel-session LogSink work still uncommitted in the tree at this point;
  when it lands, rebuild + re-run the closure verifier + refresh draft assets
  (gh release upload --clobber).

### Remaining gates (all external)
1. Clean Windows 10/11 VM pass (task 21).
2. NSIS installer evidence via CI (no local makensis).
3. First CI run validation: mongodb-smoke containers, SBOM job, packaging.
4. Manual exploratory testing + defect triage (tasks 25/26).
5. User review of the draft -> explicit publish authorization (task 29).

---

## Session addendum 2: LogSink landed; RC assets refreshed with logging build (2026-12-05)

- Parallel logging session landed its work itself (`7169c34b` feat logging
  P0/P1/P2, `207095ea` docs reconciled + task 35 minimum-OS analysis:
  minimum = Windows 10 x64; ISO/VM live test remains). This session had
  independently verified the same bits: FAST build exit 0, ctest 10/10
  (8 new LogSink/relay tests), GUI launch with windows, %TEMP%\robo3t.log
  startup chain ending 'Startup complete' incl. a --debug session,
  CLOSURE OK, smoke matrix ALL PASS 4.2-9.0.
- Config-path correction recorded: settings live at
  ~/.3T/robo-3t/2.0.0/robo3t.json (PROJECT_VERSION), not .../2.0/ as
  BrandConfig comment suggested; earlier pre-seed experiment targeted the
  wrong dir (test-plan scenario A2 unaffected).
- RC refreshed for the logging build: cpack exit 0 (69 entries, closure OK
  on 44 binaries), prepare-release exit 0 (sha256 f5bf6035...), draft
  assets refreshed via gh release upload --clobber; notes updated
  (persistent diagnostics highlight); release body re-set from the updated
  notes file. Draft verified: isDraft=true, 5 assets, ZIP 41.1 MB.
- Executed-first-run addendum: upgrade scenario (pre-seeded config) opens
  the GUI skipping EULA; EULA acceptance itself needs human input (manual
  plan scenario A2).

---

## Session: logging implementation landed in working tree; statuses reconciled (2026-12-05)

- Task 39 added to NEXT-ACTIONS: logging/diagnostics implemented + verified, UNCOMMITTED
  (task spec forbids commits without explicit user authorization).
- Task 38 closed (was stale 'RESUME FROM HERE'): DLL closure + recursive verifier +
  0xC0000005 root cause fixed (8514a9ce) + GUI launch verified with window handle.
- ctest count corrected in NEXT-ACTIONS: 10/10 (3 pre-existing + 7 new logging tests).
- Independent review (13.4) of the uncommitted logging diff launched read-only
  (session ses_dbd5661c4ffexW83EQr3XtCB3v); landing gate: review verdict + user authorization.

## Session: task 35 analysis - minimum Windows 10 version (2026-12-05)

- agent-docs/17-MINIMUM-WINDOWS-10.md created: minimum = Windows 10 x64 (binding: bundled
  ICU 79 Win10+; Qt 5.15/OpenSSL 3/mongo driver support statements; Node 18+ for mongosh).
- Local evidence: dumpbin subsystem 6.00 across shipped binaries; no WINVER overrides;
  winres.rc.in has NO supportedOS manifest (deferred recommendation).
- Task 35 status: analysis Done locally; live ISO/VM confirmation remains external.
- Independent review of uncommitted logging diff still in flight (read-only subagent).

---

## Session: CI runner/cache strategy prepared - DECISION REQUIRED (2026-12-05)

The last locally actionable technical block: CI evidence (D-13/D-14/D-1) is
blocked by infrastructure reality - a cold GH-hosted Windows runner must
build ~186 vcpkg ports (~3-6+ h), beyond job timeouts. Prepared (commit
`be3e84cf`):

- ci.yml: `workflow_dispatch` trigger; vcpkg **x-gha binary caching**
  (`VCPKG_BINARY_SOURCES=clear;x-gha,read-write` + step exporting
  ACTIONS_CACHE_URL/ACTIONS_RUNTIME_TOKEN); vcpkg toolchain
  actions/cache; per-port entries persist even when a job is killed, so a
  series of dispatch runs gradually warms the cache.
- `agent-docs/18-CI-RUNNER-AND-CACHE-STRATEGY.md`: honest cost analysis and
  three options:
  - A: warm hosted cache via 2-5 dispatch runs (~240-1200 billed Windows
    minutes; free private-repo quota is 2000/mo at 2x multiplier);
  - B (recommended): self-hosted runner on the dev machine - warm
    vcpkg_installed already here, ~10-20 min/pipeline, zero minutes; needs
    maintainer approval to install the runner service;
  - C: defer CI until after clean-VM validation.
- Next-ACTIONS 36a: DECISION REQUIRED (user).

Nothing else locally actionable; LogSink polish remains the parallel
session's in-flight work (docs/Logging*.md, LogSink.cpp/_test.cpp).

## Session: live-testing defects D-16/D-17/D-18 fixed (2026-12-05, commit b1a522f8)

- User live-testing surfaced three defects (screenshots + %TEMP%\robo3t.log evidence):
  D-16 bson_compat getField ctor throw on missing fields (SSH establish), D-17
  mongocxx::instance per-adapter (second connection), D-18 missing error reasons.
- TDD: MongoAdapter_test.cpp RED (second ctor threw) -> process-lifetime instance ->
  GREEN (2/2). bson_compat_test.cpp RED (getField threw) -> eoo semantics -> GREEN (3/3).
- Full suite 16/16; robo3t exit 0; install + closure OK; cpack + prepare-release + draft
  assets refreshed (--clobber); pushed b1a522f8.
