# Next Actions — Robo 3T Modernization

**Updated:** 2026-12-04  
**Current Phase:** 2 — Foundation (in progress)  
**Branch:** `checkpoint/modernization-phase-2`

---

## Immediate (Resume Build)

| # | Task | Priority | Status | Owner |
|---|------|----------|--------|-------|
| 0 | Tooling: `opencode2-autocontinue` loaded twice (`Duplicate plugin ID`) | Critical | **Done** (commit `70599c22`) | — |
| 1-4 | bson shim v5 + clean `robo3t.exe` build | Critical | **Done** (`d10af8f3`, `c6fdf808`; 0 errors / link OK) | — |
| 5 | Integrate `MongoAdapter` (IMongoAdapter) in `MongoWorker`/`MongoClient` | Critical | **In progress — first slice done** (2026-12-04): adapter compiled into `robomongo_adapters.lib`, bridge in `MongoWorker` (`buildConnectParams()` + `ensureMongoAdapter()`), `LoadDatabaseNames` goes through the adapter with legacy fallback; smoke test `mongo_adapter_smoke.cpp` **ALL PASS on MongoDB 4.2 / 8.0 / 9.0** (`build-adapter-smoke.ps1`, containers `rmg-smoke-42/80/90`) | — |
| 6 | Integrate `ShellAdapter` (IShellAdapter) in `MongoShell` | Critical | Not started | #4 ✅ |
| 7 | Migrate credential storage to `DpapiCredentialStore` | High | Not started | #5 |
| 8 | Run integration matrix: MongoDB 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Critical | **Started**: 4.2/8.0/9.0 smoke PASS (adapter CRUD); 5.0/6.0/7.0 pending same script | #5 |
| 9 | Add baseline automated tests (unit + integration) | High | Smoke test added; gtest target pending | #4 ✅ |

### Next steps for #5 (adapter integration slices)
1. `LoadCollectionNames` through adapter (`listCollections`) → `MongoCollectionInfo` mapping.
2. `getServerStatus`/`buildInfo` fields for `EstablishConnectionResponse` (version, storage engine).
3. Wire `SshTunnelWorker` local endpoint into `ConnectParams.uri` (removes the SSH gate in `ensureMongoAdapter`).
4. Migrate read paths: `LoadCollectionIndexesRequest` (`listIndexes`), collection stats.
5. Write paths: insert/update/delete document requests.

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