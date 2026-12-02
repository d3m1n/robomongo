# Implementation Status — Robo 3T Modernization

**Date:** 2026-12-02  
**Branch:** checkpoint/modernization-phase-2  
**Current Phase:** 2 — Foundation (In Progress)

---

## Phase 2 — Foundation Tasks

| # | Task | Status | Evidence / Notes |
|---|------|--------|------------------|
| 1 | Complete vcpkg install (qt5-base, qt5-svg, mongo-cxx-driver, openssl, libssh2, fmt, nlohmann-json, gtest) | 🔄 In Progress | Background vcpkg install running |
| 2 | Verify ATL component for VS2022 BuildTools | ⬜ Pending | Need to check if ATL installed; qt5-webengine excluded from vcpkg.json |
| 3 | CMake configure with vcpkg toolchain | ⬜ Pending | After vcpkg completes |
| 4 | Build cxx-slice.exe (mongocxx validation) | ⬜ Pending | Test against MongoDB 4.2, 8.0, 9.0 |
| 5 | Integrate MongoAdapter into main executable build | ⬜ Pending | Replace legacy MongoClient/MongoWorker |
| 6 | Replace MongoShell with IShellAdapter implementation | ⬜ Pending | Create mongosh IPC bridge adapter |
| 7 | Migrate credential storage from SimpleCrypt to DPAPI | ✅ Complete | DpapiCredentialStore implemented with migration |
| 8 | Update connection management to use IMongoAdapter | ⬜ Pending | New ConnectionSettings using adapter |
| 9 | Set up unit test harness (GoogleTest + Qt Test) | ⬜ Pending | |
| 10 | Set up integration test suite against MongoDB 4.2-9.0 | ⬜ Pending | |
| 11 | Add BSON fidelity tests (all types) | ⬜ Pending | |

---

## Key Technical Decisions (from ADRs / agent-docs/12-DECISIONS-AND-STATUS.md)

| ID | Decision | Status |
|----|----------|--------|
| D-01 | MongoDB driver: mongocxx 4.4.0 + bsoncxx | ✅ Resolved |
| D-02 | Qt version: Qt 5.15.14 LTS | ✅ Resolved |
| D-03 | C++ standard: C++17 | ✅ Resolved |
| D-04 | mongosh integration: child process + NDJSON IPC | ✅ Resolved |
| D-05 | Installer: NSIS + Portable ZIP via CPack | ⏳ Phase 5 |
| D-06 | Min Windows 10 build | ⏳ Phase 2 |
| D-07 | MongoDB matrix: 4.2.24, 5.0.33, 6.0.28, 7.0.48, 8.0.38, 9.0.8 | ✅ Resolved |
| D-08 | Signing: Unsigned v1; maintainer signs post-approval | ⏳ Phase 5 |

---

## Legacy Code Surface Analysis (for shim design)

### Files requiring legacy mongo:: types (70+ files):
- **Transport layer** (to be replaced by IMongoAdapter): MongoWorker.{h,cpp}, MongoClient.{h,cpp}, ReplicaSet.{h,cpp}, SshTunnelWorker.{h,cpp}
- **Domain objects** (need BSON shim): MongoCollectionInfo, MongoDatabase, MongoDocument, MongoFunction, MongoQueryInfo, MongoServer, MongoUser, Notifier, App
- **Shell/engine**: ScriptEngine, MongoShell, dbshell
- **GUI widgets**: BsonTreeModel, BsonTreeItem, BsonTableModel, JsonPrepareThread, ExplorerTreeItems
- **Settings**: ConnectionSettings, ReplicaSetSettings
- **Utils**: BsonUtils, HexUtils, Logger

### BSON API surface used:
- **BSONObj**: append(127), toString(116), isEmpty(82), obj(27), type(12), getField(8), done(7), appendRegex(3), appendDate(3), appendBinData(2), firstElement(2), appendNull(1), appendMaxKey(1), appendMinKey(1), appendArray(1), hasField(1), dump(1), isABSONObj(1), getOwned(1), nFields(1)
- **BSONElement**: toString(119), obj(30), number(14), date(9), getValue(7), eoo(6), fieldName(5), Double(4), Array(4), jsonString(3), regex(3), Bool(2), code(2), OID(1), isABSONObj(1), Long(1), binData(1)
- **BSONObjBuilder**: append with various types, subobjStart, subarrayStart, done
- **BSON types**: NumberInt, NumberLong, NumberDouble, Bool, String, Array, Object, Date, OID, UUID, BinData, Regex, Code, CodeWScope, Timestamp, MinKey, MaxKey, Null, Undefined, NumberDecimal

---

## Next Actions (Priority Order)

1. **Wait for vcpkg completion** → verify all packages installed
2. **Run CMake configure** with vcpkg toolchain
3. **Create BSON compatibility shim** (mongo::BSONObj → bsoncxx::document, etc.)
4. **Implement MongoShellAdapter** (IShellAdapter over mongosh IPC bridge)
5. **Wire IMongoAdapter into MongoServer/MongoWorker** (replace DBClientBase)
6. **Wire ICredentialStore into SettingsManager** (replace SimpleCrypt)
7. **Build and test** cxx-slice.exe + main executable
8. **Run mongosh IPC matrix validation** (60/60 across 6 versions)
9. **Set up CI/CD** (GitHub Actions)

---

## Docker MongoDB Matrix (Already Running)

| Container | Version | Port |
|-----------|---------|------|
| rmg42 | mongo:4.2 | 27142 |
| rmg50 | mongo:5.0 | 27150 |
| rmg60 | mongo:6.0 | 27160 |
| rmg70 | mongo:7.0 | 27170 |
| rmg80 | mongo:8.0 | 27180 |
| rmg90 | mongo:9.0 | 27190 |

---

## mongosh IPC Bridge (poc/mongosh-ipc/)

- **Protocol**: NDJSON over stdin/stdout
- **Bridge**: bridge/bridge.js — spawns mongosh with `--eval` or `--shell`
- **Test**: test-bridge.js — 60 conformance checks
- **Matrix runner**: run-matrix.ps1 — runs against all 6 MongoDB versions
- **Status**: 60/60 passing on all 6 versions (Phase 1 complete)

---

## Open Questions / Blockers

1. **ATL component**: VS2022 BuildTools needs ATL for qt5-webengine — currently excluded from vcpkg.json
2. **qscintilla**: Need to use vcpkg qscintilla (2.14.1) instead of embedded 2.8.4
3. **esprima**: Legacy JS parser used by ScriptEngine — replace with mongosh for syntax features
4. **QJson**: Legacy QJson library — replace with nlohmann-json (already in vcpkg)
5. **Minimum Windows version**: To be determined after dependency audit (Phase 2)