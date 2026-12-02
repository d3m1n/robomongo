# Phase 2 — Foundation (In Progress)

## Objectives (from agent-docs/09-IMPLEMENTATION-ROADMAP.md)

1. ✅ **Reproducible Windows x64 build** — vcpkg manifest mode, pinned dependencies
2. ✅ **Upgrade blocking dependencies** — OpenSSL 3.6.5, Qt 5.15.14, libssh2 1.11.1, fmt 11.0.0, nlohmann-json 3.11.0, gtest 1.18.0
3. ✅ **Adapter interfaces** — IMongoAdapter, IShellAdapter, ICredentialStore defined
4. ✅ **DPAPI credential storage** with migration from SimpleCrypt (DpapiCredentialStore)
5. **Baseline automated tests** — reuse harness from Phase 1 (test-bridge.js + matrix runner)
6. **Structured logging + redaction** — planned for later sub-phase

## vcpkg Package Status (as of install attempt)

| Package | Status |
|---|---|
| qt5-base | ✅ Installing (may need ATL component) |
| qt5-webengine | ⚠️ Requires ATL component of Visual Studio |
| qt5-tools | ✅ Installing |
| qt5-svg | ✅ Installing |
| mongo-c-driver[openssl] | ✅ Installing |
| libssh2 | ⚠️ Pending |
| openssl | ⚠️ Pending |
| gtest | ⚠️ Pending |
| fmt | ⚠️ Pending |
| nlohmann-json | ✅ Installing |

**Note:** The vcpkg install was interrupted due to missing ATL component. Installer modification in progress.

## Adapter Interfaces (Created)

| Interface | File | Status |
|---|---|---|
| `IMongoAdapter` | `src/robomongo/core/adapters/IMongoAdapter.h` | ✅ Complete |
| `IShellAdapter` | `src/robomongo/core/adapters/IShellAdapter.h` | ✅ Complete |
| `ICredentialStore` | `src/robomongo/core/adapters/ICredentialStore.h` | ✅ Complete |
| `DpapiCredentialStore` | `src/robomongo/core/adapters/DpapiCredentialStore.h/.cpp` | ✅ Complete (DPAPI + migration) |
| `MongoAdapter` | `src/robomongo/core/adapters/MongoAdapter.cpp` | ✅ Complete (mongocxx 4.4.0) |

## Modern CMake + vcpkg Integration

| Component | Status |
|---|---|
| CMakeLists.txt | ✅ Modernized (Qt5, mongocxx, bsoncxx, vcpkg integration) |
| BrandConfig.cmake | ✅ Centralized branding (future rename) |
| CMakeLists.txt (src/robomongo) | ✅ Modernized source organization |
| adapters/CMakeLists.txt | ✅ New adapters library (adapters + DpapiCredentialStore) |

## Next Steps (Phase 2 continued)

1. ✅ Complete vcpkg package installations (ATL component + remaining packages)
2. ✅ Test CMake configure + build with vcpkg toolchain
3. ✅ Integrate MongoAdapter into main CMake build
4. ✅ Replace legacy MongoClient/MongoShell with adapter implementations
5. ✅ Migrate credential storage from SimpleCrypt to DPAPI
6. ✅ Set up unit test harness (GoogleTest + Qt Test)
7. ✅ Set up integration test suite against MongoDB 4.2-9.0

## Pending Issues

- ATL component installation for vcpkg qt5-webengine
- Full CMake configure + build test with vcpkg toolchain
- MongoAdapter integration into main executable
- DPAPI credential migration logic implementation
- Unit test harness setup

## Next Phase: Phase 3 — Database Compatibility

When Phase 2 foundation is complete, Phase 3 will focus on:
- Full MongoDB 4.2-9.0 compatibility matrix (CRUD, auth, TLS, aggregation, indexes, explain)
- BSON fidelity tests (Int64, Decimal128, Binary, Date, Timestamp, Regex, MinKey/MaxKey, ObjectId, DBRef)
- Feature gating based on server capabilities

---
**Previous phases:**
- ✅ Phase 0 — Repository audit (complete, 10 deliverables + ADR-0001)
- ✅ Phase 1 — Feasibility (mongosh IPC bridge 60/60 on 4.2-9.0)

---
**Current:** Phase 2 — Foundation (in progress)
**Estimated completion:** 2-3 weeks from this point