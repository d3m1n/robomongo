# Next Actions — Robo 3T Modernization

**Updated:** 2026-12-04  
**Current Phase:** 2 — Foundation (in progress)  
**Branch:** `checkpoint/modernization-phase-2`

---

## Immediate (Resume Build)

| # | Task | Priority | Status | Owner |
|---|------|----------|--------|-------|
| 0 | Tooling: `opencode2-autocontinue` loaded twice (`Duplicate plugin ID`) | Critical | **Done** (commit `70599c22`, verified via `GET /api/plugin` — 1 active instance, 0 failed) | — |
| 1 | Fix `MongoServer.cpp` std::stringstream operator<< error | Critical | **Done** (2026-12-04: `#include <sstream>` + shim `StringBuilder`; compiles) | — |
| 2 | Fix remaining MD5 API usages in `MongoCollection.cpp`, `MongoDocument.cpp`, `MongoQueryInfo.cpp` | Critical | **Done** (2026-12-04: all `.cpp` in `DOMAIN/LEGACY` sets compile — 0 C-errors in build `20261204c`; MD5 shim + `digestToString` in place) | — |
| 3 | Verify `BSONObjBuilder::append(BSONElement)` single-arg overload | High | **Done** (overload exists; `Notifier.cpp` `builder.append(id)` compiles) | — |
| 4 | Achieve clean `robo3t.exe` build (Release x64) | Critical | **Done** (2026-12-04 01:25: `BUILD_EXIT=0`, `robo3t.exe` 2.4 MB, 0 errors / 23 warnings; log `build-robo3t-20261204g.log`; commit `d10af8f3` + link fixes) | — |

---

## Next: Phase 2 adapter integration (unblocked by #4)

| # | Task | Priority | Status | Dependencies |
|---|------|----------|--------|--------------|
| 5 | Integrate `MongoAdapter` (IMongoAdapter) in `MongoWorker`/`MongoClient` | Critical | Not started | #4 ✅ |
| 6 | Integrate `ShellAdapter` (IShellAdapter) in `MongoShell` | Critical | Not started | #4 ✅ |
| 7 | Migrate credential storage to `DpapiCredentialStore` | High | Not started | #5 |
| 8 | Run integration matrix: MongoDB 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Critical | Not started | #5, #6 |
| 9 | Add baseline automated tests (unit + integration) | High | Not started | #4 ✅ |

---

## Phase 3 — Database Compatibility

| # | Task | Priority | Status |
|---|------|----------|--------|
| 10 | Implement driver adapter (CRUD, topology, auth) | Critical | Not started |
| 11 | Implement URI parsing & connection string support | Critical | Not started |
| 12 | Implement BSON conversion layer (all types) | Critical | Not started |
| 13 | Implement capability detection (server version, features) | High | Not started |
| 14 | Implement indexes, aggregation, explain | High | Not started |

---

## Phase 4 — Shell Modernization

| # | Task | Priority | Status |
|---|------|----------|--------|
| 15 | Production `ShellProcessAdapter` (session mgmt, cred handoff) | Critical | Not started |
| 16 | Preserve shell tabs, history, autocomplete UX | High | Not started |
| 17 | Implement cancellation, error handling, startup behavior | High | Not started |
| 18 | Document parity gaps vs legacy shell | Medium | Not started |

---

## Phase 5 — Windows Productization

| # | Task | Priority | Status |
|---|------|----------|--------|
| 19 | NSIS installer + Portable ZIP via CPack | Critical | Not started |
| 20 | Settings migration (legacy → modern) | High | Not started |
| 21 | Clean Windows 10/11 x64 validation | Critical | Not started |
| 22 | Application identity & branding config | Medium | Not started |
| 23 | Dependency/license/SBOM output | High | Not started |

---

## Phase 6 — Release Candidate

| # | Task | Priority | Status |
|---|------|----------|--------|
| 24 | Freeze scope, run full CI matrix | Critical | Not started |
| 25 | Manual exploratory testing | High | Not started |
| 26 | Triage all defects | Critical | Not started |
| 27 | Prepare changelog, release notes, checksums, notices | High | Not started |
| 28 | Create GitHub Draft Release | Critical | Not started |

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
| 33 | GitHub Actions CI pipeline (build, test, matrix) | High | Not started |
| 34 | Code signing certificate procurement | Medium | Not started |
| 35 | Minimum Windows 10 build determination | Medium | Not started |
| 36 | Exact CI image strategy per MongoDB version | Medium | Not started |

---

## Validation Commands

```powershell
# Configure
cmake -S . -B D:\dev\robomongo-build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=D:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DCMAKE_BUILD_TYPE=Release

# Build adapters
cmake --build D:\dev\robomongo-build --config Release --target robomongo_adapters

# Build GUI
cmake --build D:\dev\robomongo-build --config Release --target robo3t 2>&1 | `
  Out-File build-scripts\build-robo3t.log -Encoding utf8

# Run tests (when available)
cmake --build D:\dev\robomongo-build --config Release --target robomongo_unit_tests
ctest --test-dir D:\dev\robomongo-build --output-on-failure -C Release
```