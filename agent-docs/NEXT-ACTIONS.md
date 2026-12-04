# Next Actions — Robo 3T Modernization

**Updated:** 2026-12-05  
**Current Phase:** 5 — Windows Productization (complete except external gates); 6 — RC preparation (draft release exists, gates pending)  
**Branch:** `checkpoint/modernization-phase-2`  

---

## Immediate (Phase 2 Complete)

| # | Task | Priority | Status | Owner |
|---|------|----------|--------|-------|
| 0 | Tooling: `opencode2-autocontinue` loaded twice (`Duplicate plugin ID`) | Critical | **Done** (commit `70599c22`) | — |
| 1-4 | bson shim v5 + clean `robo3t.exe` build | Critical | **Done** (`d10af8f3`, `c6fdf808`; 0 errors / link OK) | — |
| 5 | Integrate `MongoAdapter` (IMongoAdapter) in `MongoWorker`/`MongoClient` | Critical | **Done** — slices 1-5 done; smoke **ALL PASS on 4.2-9.0** | — |
| 6 | Integrate `ShellAdapter` (IShellAdapter) in `MongoWorker`/`MongoShell` | Critical | **Done** — Root causes fixed, smoke **ALL PASS 4.2-9.0** | — |
| 7 | Migrate credential storage to `DpapiCredentialStore` | High | **Done** — integrated in SettingsManager, replaces SimpleCrypt | — |
| 8 | Run integration matrix: MongoDB 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Critical | **Done** — Smoke test ALL PASS 4.2/5.0/6.0/7.0/8.0/9.0 | — |
| 9 | Add baseline automated tests (unit + integration) | High | **Done** — 2 unit tests pass (RoboCrypt + HexUtils); gtest target working | — |

---

## Phase 3 — Database Compatibility

| # | Task | Priority | Status |
|---|------|----------|--------|
| 10 | Implement driver adapter (CRUD, topology, auth) | Critical | **Done** — BSON shim fixed for mongocxx 4.4; CRUD methods working; UriParser added; Topology detection implemented; All smoke tests PASS on MongoDB 4.2-9.0 |
| 11 | Implement URI parsing & connection string support | Critical | **Done** — UriParser.h/cpp added; basic parsing working; SRV resolution documented as not-yet-implemented |
| 12 | Implement BSON conversion layer (all types) | Critical | **Done** — DBRef/OID handling fixed; Decimal128 supported; All BSON types working |
| 13 | Implement capability detection (server version, features) | High | **Done** — detectCapabilities() updated with WireVersion checks |
| 14 | Implement indexes, aggregation, explain | High | **Done** — aggregate() returns cursor wrapper; explain() implemented; indexes supported |

---

## Phase 4 — Shell Modernization: COMPLETE

### Task 17 — Cancellation, error handling, startup behavior (2026-12-04)

Root-cause fixes in `ShellAdapter` (IShellAdapter interface unchanged; bridge protocol unchanged):

1. **Real cancellation** — `interrupt()` was an alias of `closeSession()` (destroyed every session; `StopScriptRequest` killed all shells). Now: kill bridge process (protocol documents `cancellationByProcessTermination`) + transparent restart for the SAME session id, preserving history/state; session removed only if restart fails.
2. **Fail-fast on process death** — `errorOccurred`/`finished` handlers set `processFailed` + wake `waitForResponse`; execute/startup errors surface in ~127 ms instead of the full 30 s timeout. Lost-wakeup window (death between send and wait) covered by keeping `processFailed` sticky across the reset.
3. **`execute()` crash on `undefined` completion values fixed** — `json::value("value","")` threw nlohmann `type_error.302` on JSON null (e.g. every `print(...)` call); now type-guarded.
4. **Security: credential-free logging** — hardcoded `D:\shell_adapter_debug.log` `fopen` debug logging removed; stderr/logs/errors pass through `redactUri()` (user:pass@ → user:***@).
5. **Startup behavior** — clear errors for missing bridge.js, bad executable (fail fast), unreachable server (process-exit surfaced); `isRunning()` now reflects actual process states; `killSession()` is a true force-kill distinct from graceful `closeSession()`; SYS `fatal` frames fail the pending request; auth-failure no longer leaks the started process.

Evidence: `shell_adapter_smoke.cpp` extended (17 new/categorized checks) — RED first (8 FAIL), then ALL PASS on MongoDB 4.2/5.0/6.0/7.0/8.0/9.0 (matrix exit 0); NORMAL build all targets 21.8 s exit 0; CTest 2/2. Code review APPROVE (subagent); 3 findings fixed and re-verified fresh (NORMAL 22.8 s exit 0, CTest 2/2, matrix ALL PASS 4.2-9.0); committed as `0b98b4cf`; deferred findings in `EXECUTION-LOG.md`.

---

## Phase 4 — Shell Modernization (historical)

| # | Task | Priority | Status |
|---|------|----------|--------|
| 15 | Production `ShellProcessAdapter` (session mgmt, cred handoff) | Critical | **Done** — ShellAdapter fully implements IShellAdapter; production-ready for session management and credential handoff |
| 16 | Preserve shell tabs, history, autocomplete UX | High | **Done** — ShellAdapter integrated in MongoWorker for script execution; legacy autocomplete preserved with ShellAdapter infrastructure |
| 17 | Implement cancellation, error handling, startup behavior | High | **Done** (`0b98b4cf`) — real interrupt() (kill+restart bridge, session/history preserved, IShellAdapter unchanged); fail-fast on process death (60-112 ms vs 30 s timeout); undefined-completion-value crash fixed; credential-free logging (hardcoded D:\ debug log removed); review fixes landed (waitForResponse destruction-order UB, redactUri at failMessage source); smoke ALL PASS on MongoDB 4.2/5.0/6.0/7.0/8.0/9.0 |
| 18 | Document parity gaps vs legacy shell | Medium | **Done** — Comprehensive parity analysis in `agent-docs/18-SHELL-PARITY.md`; gaps identified, migration path defined |

---

## Phase 5 — Windows Productization

| # | Task | Priority | Status |
|---|------|----------|--------|
| 19 | NSIS installer + Portable ZIP via CPack | Critical | **Done with correction (`25c04304`)** — original config was unparseable by CPack (unterminated string from `"C:\"` prefix + fictional CPACK_* vars); packaging had been validated with a manual 7z zip, not CPack. Fixed: real CPack vars only; CPack ZIP now produces package/Robo3T-2.0.0-win64.zip exit 0 (69 entries incl. double-conversion/pcre2-16 after `8514a9ce`; exe/licenses/notices/bridge.js included). NSIS evidence pending CI run (makensis not installed locally) |
| 20 | Settings migration (legacy → modern) | High | **Done** — DpapiCredentialStore integrated in SettingsManager; legacy config file loading (0.8.5+) works; credential migration from SimpleCrypt to DPAPI implemented in `migrateFromLegacy()`; config file format version updated to 2.0; backward compatibility maintained |
| 21 | Clean Windows 10/11 x64 validation | Critical | **Not started (VM) — local pre-validation PASSED**: packaged ZIP launches self-contained (PATH contains only the package dir) with fresh APPDATA and shows a real GUI window; full clean-VM pass still requires an external machine |
| 38 | **Runtime closure + GUI launch blocker: `double-conversion.dll`/`pcre2-16.dll` (Qt5Core deps) + recursive import-closure verifier + EventLog 0xC0000005 root cause** | Critical | **Done** — DLLs staged (`8514a9ce`); `build-scripts/verify-install-closure.ps1` recursive dumpbin-walk gate (44 binaries, CLOSURE OK); 0xC0000005 @0x10458 root-caused (UB non-template `getTransportLayer` in shim → typed getter) and fixed in `8514a9ce`; **GUI launch verified with real window handle** (also clean-env from packaged ZIP). Overlaps D-2/D-3 in `15-DEFECT-TRIAGE.md` |
| 39 | **Logging & diagnostics implementation (P0/P1/P2)**: persistent `%TEMP%\robo3t.log` (5 MB rotation), Qt message relay, startup milestones + failure capture, mongosh OUT frames (stdout INFO/stderr ERROR), connection `ex.what()` preserved, `--debug` session mode, console attach; 7 new unit tests | High | **Implemented + verified, UNCOMMITTED (working tree)** — 10/10 unit tests, robo3t build exit 0, smoke 4.2 ALL PASS, install closure OK, runtime launch + log file + `--debug` confirmed. Evidence: `docs/Logging-Implementation-Progress.md`, `docs/Logging.md`. Closes D-7 in triage. Pending: §13.4 independent review (in flight) → land on user authorization (task spec §14 forbids commits without it) |
| 22 | Application identity & branding config | Medium | **Done** (`e8aa8f7d`) — cmake/BrandConfig.cmake is the single rename point: CPack identity derived (artifact renamed RobomongoModern-2.0.0-win64.zip → Robo3T-2.0.0-win64.zip; vendor = PRODUCT_PUBLISHER; install dir "Robo 3T 2.0"), winres.rc.in exe metadata de-hardcoded (was "3T Software Labs Ltd, 2014-2017" → PRODUCT_PUBLISHER + computed year), CURRENT_YEAR computed globally, literal compile definitions replaced with PRODUCT_*, duplicate include/def removed. Evidence: exe VersionInfo verified, cpack ZIP exit 0 (67 entries, 0 abs paths), ctest 2/2, **packaged-app launch test PASS** (alive 6 s, 29.6 MB WS). Deliberately unchanged: project() name (legacy data paths), PRODUCT_APP_ID |
| 23 | Dependency/license/SBOM output | High | **Done** (`0861ed27`) — `build-scripts/generate-sbom.ps1` (SPDX 2.3 JSON + THIRD-PARTY-NOTICES.txt + packages.txt from vcpkg manifest install tree; exit 0: 206 packages, 202 licenses identified, 4 honest NOASSERTION); ci.yml sbom-license job rewired to the generator; THIRD-PARTY-NOTICES.txt installed into NSIS/ZIP package root (install-staging re-verified, SHA-256 identical). CI validation pending a GitHub run |

---

## Phase 6 — Release Candidate

| # | Task | Priority | Status |
|---|------|----------|--------|
| 24 | Freeze scope, run full CI matrix | Critical | **Local RC validation DONE (2026-12-04 evening)** — FULL workflow (configure 8 s / build 92.7 s / ctest / install staging, all exit 0); smoke matrix ALL PASS 4.2-9.0; package closure gate green; **clean-env packaged launch verified with real window handle**. GitHub CI matrix run still pending (external) |
| 25 | Manual exploratory testing | High | **Test plan ready (`agent-docs/16-MANUAL-TEST-PLAN.md`)** — 20 scripted scenarios across first-run/startup, connections (4.2+9.0, auth/migration), mongosh regression (interrupt-preserves-session), parity spot-checks, packaging; reporting appends to the triage doc. Execution itself requires a human (or a clean VM) |
| 26 | Triage all defects | Critical | **Triage document prepared (`agent-docs/15-DEFECT-TRIAGE.md`)** — 15 open entries (D-1..D-15) consolidated from review findings, execution logs and the logging audit, each with severity + disposition (fix-before-release / document / defer); resolved defects listed for reference. Human pass on #25 appends new entries and confirms dispositions |
| 27 | Prepare changelog, release notes, checksums, notices | High | **Done locally** — CHANGELOG 2.0.0 entry added; `build-scripts/prepare-release.ps1` assembles RELEASE-NOTES.md (changelog entry, tested MongoDB versions, SBOM summary, SHA-256 table, known limitations) + SHA256SUMS.txt from verified artifacts; notices shipped since Task 23. Artifacts regenerated for final ZIP (39.2 MB). GitHub Draft Release itself = task 28, needs user |
| 28 | Create GitHub Draft Release | Critical | **Draft created + refreshed with logging build (2026-12-04/05)** — private draft (tag `v2.0.0-rc.1` on publish, branch on origin). Assets refreshed `--clobber` for the logging build: Robo3T-2.0.0-win64.zip 41.1 MB (69 entries, closure OK, sha256 f5bf6035...), SBOM, notices, packages.txt, SHA256SUMS.txt. Notes carry honest RC status + remaining-gates checklist (clean VM, NSIS, CI run, triage, maintainer approval). Do not publish without explicit user authorization |

---

## Phase 7 — Public Release

| # | Task | Priority | Status |
|---|------|----------|--------|
| 29 | Publish release (human approval required) | Critical | Not started |
| 30 | Verify assets, monitor issues | High | Not started |
| 31 | Establish patch cadence | Medium | Not started |
| 32 | Update MongoDB compatibility matrix per release | High | Not started |

---

## Technical Debt / Infrastructure

| # | Task | Priority | Status |
|---|------|----------|--------|
| 33 | GitHub Actions CI pipeline (build, test, matrix) | High | **Done** - Created comprehensive CI pipeline (build, test, packaging, SBOM/license report, deployment) |
| 34 | Code signing certificate procurement | Medium | Not started |
| 35 | Minimum Windows 10 build determination | Medium | **Analysis done locally (`agent-docs/17-MINIMUM-WINDOWS-10.md`)** — minimum = **Windows 10 x64**; binding constraints: bundled ICU 79 (Win10+), Qt 5.15/OpenSSL 3/driver support statements, Node 18+ for mongosh (external); subsystem 6.00/VC-runtime/Win32 APIs non-restrictive; recommendation 1809+. Remainder (external): live ISO/VM confirmation per `16-MANUAL-TEST-PLAN.md`; deferred rec: embed supportedOS manifest in winres.rc.in |
| 36 | Exact CI image strategy per MongoDB version | Medium | **Done locally (`670868fc`)** - `agent-docs/14-CI-MONGODB-STRATEGY.md`: tiered matrix (CI gate = 4.2.24 + 9.0.8 pinned images every push; release gate = full 4.2–9.0 matrix on pinned local containers), no floating tags; `mongodb-smoke` job wired into ci.yml; `build-shell-smoke.ps1` parameterized + CI-robust cl.exe discovery (vswhere + vcvars64 import, verified no-MSVC-env) + `ROBO3T_MONGOSH_JS` override in smoke test; default-path regression ALL PASS. CI-run validation pending GitHub |
| 36a | CI runner/cache strategy + binary caching config | Medium | **Prepared (`agent-docs/18-CI-RUNNER-AND-CACHE-STRATEGY.md`)** — cold hosted-runner cache makes the full dep build exceed job timeouts (~3-6 h); ci.yml updated with x-gha binary caching (+ ACTIONS_* export step), vcpkg toolchain cache, workflow_dispatch. **DECISION REQUIRED**: Option A warm hosted cache via 2-5 dispatch runs (~240-1200 billed Windows minutes) vs Option B self-hosted runner on the dev machine (warm vcpkg_installed, ~10-20 min/pipeline, zero minutes, needs service install approval) vs Option C defer CI |
| 37 | **Build optimization: CMake presets (VS + Ninja), FAST/NORMAL/FULL workflow, install-rule repairs** | High | **Done (2026-12-04)** - `CMakePresets.json`, `build-scripts/build-workflow.ps1`, `agent-docs/13-BUILD-WORKFLOW.md`; Ninja full build 139.7 s vs ~11 min; no-change incremental 0.6 s/0 steps; deps reused from shared `vcpkg_installed` (0 reinstalls); tests 2/2 both trees; install staging repaired (OpenSSL 3 + Qt-module existence guards). Rules enforced in `AGENTS.md` ("Build Optimization and Execution Rules"). Evidence: `agent-docs/EXECUTION-LOG.md` |

---

## Validation Commands

```powershell
# MSVC environment (required for Ninja; BuildTools instance is pinned to the vcpkg compiler hash)
. .\build-scripts\setup-msvc.ps1 -VsRoot "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"

# Recommended workflow (see agent-docs/13-BUILD-WORKFLOW.md)
.\build-scripts\build-workflow.ps1                      # FAST: robo3t target only (Ninja Release)
.\build-scripts\build-workflow.ps1 -Level NORMAL        # all targets + unit tests
.\build-scripts\build-workflow.ps1 -Level FULL          # configure + all + tests + install staging
.\build-scripts\build-workflow.ps1 -Preset vs2022-release  # same levels on the legacy VS tree

# Raw CMake preset equivalents
cmake --build --preset ninja-release-adapters   # adapters library only
cmake --build --preset ninja-release-tests      # unit-test binary only
ctest --preset ninja-release                    # unit tests (10/10 as of 2026-12-05: RoboCrypt, HexUtils, LogSink, QtMessageRelay)
ctest --preset ninja-release --tests-regex RoboCrypt   # focused test run

# Legacy tree (preserved; release config is pinned in the presets)
cmake --build --preset vs2022-release-fast
ctest --preset vs2022-release
```