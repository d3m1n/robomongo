# Execution Log — Robo 3T Modernization

**Started:** 2026-12-02  
**Agent:** Autonomous Technical Lead (multi-role)

---

## Phase 0 — Repository Audit (2026-12-02)

### Actions

| Time | Action | Details |
|------|--------|---------|
| 00:00 | Repository inspection | `git status`, `git log`, `git ls-files`, directory structure |
| 00:15 | Documentation review | Read all 13 `agent-docs/*.md` files |
| 00:45 | Source code audit | Explored `src/robomongo/`, `cmake/`, `docs/`, `install/`, `bin/`, `static_analysis/` |
| 01:30 | Build system analysis | Read `CMakeLists.txt`, all `cmake/*.cmake`, `docs/BuildRobo3TOnWindows.md` |
| 02:00 | Dependency inventory | Cataloged vendored deps (`third-party/`), licenses, `LICENSE`, `COPYRIGHT` |
| 02:30 | Test baseline | Read `src/robomongo-unit-tests/`, `.travis.yml`, `static_analysis/` reports |
| 03:00 | Security audit | Analyzed `SimpleCrypt`/`RoboCrypt`, credential storage, TLS config, SSH, logging |
| 03:30 | Feature inventory | Mapped all UI features from source + menus + dialogs |
| 04:00 | Legacy shell analysis | Traced `MongoShell` → `ScriptEngine` → `mongo::ScriptEngine` (MozJS-60) → object files |
| 04:30 | MongoDB driver analysis | Traced `MongoClient` → `DBClientConnection`/`DBClientReplicaSet` → legacy driver |
| 05:00 | Environment setup | Installed cmake 3.31.6, ninja 1.13.2, mongosh 2.4.2, Docker containers (MongoDB 4.2, 8.0) |
| 05:30 | Feasibility Probe 1 | Tested mongosh basic execution, `require('mongodb')` — not exposed globally |
| 06:00 | Feasibility Probe 2 | Built structured IPC bridge (stdin JSON Lines → stdout JSON frames) |
| 06:30 | Feasibility Probe 3 | **Full BSON/EJSON round-trip test** against MongoDB 4.2 and 8.0 — **ALL types preserved** |
| 07:00 | Feasibility Probe 4 | SCRAM-SHA-256 auth, multiple sessions, cancellation, error handling — all working |
| 07:30 | Audit deliverable creation | Created `audit/` with 10 files + ADR-0001 |
| 08:00 | Status update | Updated `agent-docs/12-DECISIONS-AND-STATUS.md` |

### Commands Executed (Key)

```bash
# Repository
git status --short; git log --oneline -20; git ls-files | measure; git submodule status

# Source exploration
Get-ChildItem src -Recurse -Depth 1; grep -r "mongo::" src/robomongo --include="*.cpp" --include="*.h" | head -50

# Build docs
cat docs/BuildRobo3TOnWindows.md; cat cmake/FindMongoDB.cmake; cat cmake/RobomongoPackage.cmake

# Dependencies
cat LICENSE; cat COPYRIGHT; ls src/third-party/

# Environment
cmake --version; ninja --version; mongosh --version; docker version

# MongoDB test instances
docker network create rmg-net
docker run -d --name rmg42 --network rmg-net -p 27142:27017 mongo:4.2 --auth
docker run -d --name rmg80 --network rmg-net -p 27180:27017 mongo:8.0 --auth
docker exec rmg42 mongo --quiet --eval "db.adminCommand({createUser:'admin',pwd:'r0bo-test-pw',roles:[{role:'root',db:'admin'}]})"
docker exec rmg80 mongosh --quiet -u admin -p r0bo-test-pw --authenticationDatabase admin --eval "printjson(db.adminCommand({getParameter:'authenticationMechanisms'}).parameters)"

# mongosh Probe 1
mongosh --nodb --quiet --eval "printjson({v: version, hasMongoClient: typeof MongoClient, hasEJSON: typeof EJSON})"

# mongosh Probe 2 (bridge_probe.js - stdin/stdout JSON Lines)
$lines = @('{"id":1,"op":"auth","user":"admin","password":"r0bo-test-pw"}', ...) -join "`n"
$lines | mongosh --quiet --file bridge_probe3.js "mongodb://127.0.0.1:27142/test"

# Probe 3 (bridge_probe3.js - full BSON/EJSON round-trip)
# Tested all BSON types: Int64, Decimal128, Date, Timestamp, Binary(0x00/0x04), Regex, MinKey, MaxKey, ObjectId, DBRef
# Results: Canonical EJSON round-trip PRESERVES ALL TYPES on both MongoDB 4.2 and 8.0
```

### Test Results (Feasibility Probes)

| Probe | Target | Result | Evidence |
|-------|--------|--------|----------|
| 1 | mongosh basic | `require('mongodb')` not exposed | Expected — driver internal |
| 2 | IPC bridge | JSON Lines protocol works | Structured request/response frames |
| 3 | BSON/EJSON round-trip | **ALL TYPES PRESERVED** | Canonical EJSON `{"$numberLong": "..."}`, `{"$numberDecimal": "..."}`, `{"$date": {"$numberLong": "..."}}`, `{"$binary": {"base64": "...", "subType": "00/01"}}`, `{"$regularExpression": {...}}`, `{"$minKey": 1}`, `{"$maxKey": 1}`, `{"$oid": "..."}`, `{"$ref": "...", "$id": ..., "$db": "..."}` |
| 4 | Auth + sessions | SCRAM-SHA-256 works on 4.2 & 8.0 | `db.auth({user, pwd, mechanism})` |
| 4 | Multi-session | Independent mongosh processes | Each tab = separate process |
| 4 | Cancellation | Process kill / stdin close | Clean termination |
| 4 | Error handling | Structured `{ok:0, error, name, code, codeName}` | `MongoServerError`, `TypeError`, etc. |

### Files Created (Phase 0 Deliverables)

| File | Description |
|------|-------------|
| `audit/repository-inventory.md` | Complete repo structure, source layout, build system, licensing |
| `audit/dependency-inventory.csv` | 28 dependencies with version, license, linkage, status, recommendations |
| `audit/build-baseline.md` | Documented Windows build process (VS2017, Qt 5.12.8, OpenSSL 1.1.1f, SCons, NSIS) |
| `audit/test-baseline.md` | 3 unit tests only; no integration/E2E; feasibility probe results |
| `audit/security-baseline.md` | 12 findings (3 Critical, 5 High, 4 Medium); SimpleCrypt = Critical |
| `audit/feature-inventory.md` | 92 features across 9 categories; 0 tested; regression importance |
| `audit/shell-runtime-analysis.md` | Legacy shell (in-process MozJS) vs mongosh (child process IPC) — probes proven |
| `audit/modernization-risks.md` | 25 risks (4 Critical, 11 High, 10 Medium); heat map; mitigation by phase |
| `audit/architecture-proposal.md` | Target architecture (Qt6, mongocxx, mongosh IPC, vcpkg, DPAPI, C++20) |
| `audit/adr/0001-modernization-direction.md` | ADR: Replace MongoDB fork with mongocxx + mongosh |

### Decisions Made

| ID | Decision | Status |
|----|----------|--------|
| ADR-0001 | Replace legacy MongoDB fork with mongocxx + mongosh | Proposed (awaiting review) |
| Architecture | Qt 6.5+ LTS, C++20, vcpkg manifest, DPAPI, NSIS/CPack | Proposed |
| Shell IPC | Child process + JSON Lines (stdin/stdout) | Validated by probes |

### Known Defects & Risks (Carried Forward)

| Risk | Severity | Phase to Resolve |
|------|----------|------------------|
| SimpleCrypt credential encryption (XOR, static key) | Critical | Phase 2 (DPAPI migration) |
| SSPL license conflict (MongoDB fork) | Critical | Phase 1 (replace fork) |
| Legacy driver build dependency | Critical | Phase 1 (mongocxx vertical slice) |
| mongosh IPC not standardized | High | Phase 1 (pin version, bundle) |
| Qt 5.12.8 EOL | High | Phase 1 (Qt6 PoC) |
| OpenSSL 1.1.1f EOL | High | Phase 2 (OpenSSL 3.x) |
| No automated tests | High | Phase 2 (test infra) |
| Settings migration | High | Phase 2 |
| Shell autocomplete gap | Medium | Phase 4 (accept gap v1) |

### Next Phase Proposal: Phase 1 — Feasibility Prototypes

**Four parallel workstreams (2-3 weeks each):**

1. **MongoDB Driver Vertical Slice** — mongocxx + bsoncxx compile, connect to 4.2/8.0, CRUD, TLS, SCRAM-SHA-256, BSON round-trip
2. **mongosh IPC Bridge** — Production-ready `ShellProcessAdapter` with JSON Lines protocol, session management, credential hand-off, cancellation, EJSON parsing
3. **Qt 6.5+ Compile Test** — Core app (MainWindow, Explorer, Editor, WebEngine) compiles on Qt6 + QScintilla2 + vcpkg
4. **Windows Installer Prototype** — NSIS + CPack staging: Qt deploy, mongosh bundle, OpenSSL3, libssh2, portable ZIP

**Gate:** All four prototypes demonstrate technical feasibility. Maintainer reviews ADR-0001 and architecture proposal.

---

## Phase 1 — Feasibility (Not Started)

*To be updated after Phase 1 completion.*

---

## Phase 2 — Foundation (Not Started)

*To be updated after Phase 2 completion.*

---

## Phase 3 — Database Compatibility (Not Started)

*To be updated after Phase 3 completion.*

---

## Phase 4 — Shell Modernization (Not Started)

*To be updated after Phase 4 completion.*

---

## Phase 5 — Windows Productization (Not Started)

*To be updated after Phase 5 completion.*

---

## Phase 6 — Release Candidate (Not Started)

*To be updated after Phase 6 completion.*

---

## Phase 7 — Public Release (Not Started)

*To be updated after Phase 7 completion.*
---

## Tooling fix (2026-12-03) - opencode2-autocontinue plugin

| Item | Detail |
|------|--------|
| Symptom | Auto-continue stopped working; plugin registered twice in the project |
| Evidence | `opencode api get "/api/plugin?location[directory]=D:/MyProjects/robomongo"` returned two `opencode2-autocontinue` entries: one `active` (auto-discovered from `.opencode/plugins/`) and one `{"status":"failed","error":"Duplicate plugin ID: opencode2-autocontinue"}` |
| Root cause | OpenCode auto-discovers immediate package directories under `.opencode/plugins/`. The `plugins` entry in `opencode.json` (commit 0cebe09c) loaded the same directory a second time; the duplicate carried the `options` block, so its settings were dropped. Plugin IDs must be unique per location. |
| Fix | Removed the `plugins` entry from `opencode.json` (kept only `$schema`); the single auto-discovered instance now reads settings from `.opencode/opencode2-autocontinue.json` |
| Validation | Same API call: 105 plugins, one `opencode2-autocontinue` (`source=local`, `status=active`), zero entries with `status != active`, zero `Duplicate plugin ID` matches |
| Docs | Plugin README: registration section now states the two loading paths are mutually exclusive and documents the duplicate-ID failure and the verification command |

---

## Phase 2 build unblock (2026-12-04) - bson shim v3 fixes

Build evidence: `build-scripts/build-robo3t-20261204c.log` — **0 compile errors** (previously ~180 unique C-errors); `build-robo3t-20261204g.log` — **link success, `robo3t.exe` produced (2 416 640 bytes), `BUILD_EXIT=0` at 01:25**.

| Change | File | Notes |
|--------|------|-------|
| `Date_t` is now a class (ms since epoch) with `toMillisSinceEpoch()/toString()` | `bson_compat.h` | legacy code treats it as an object; `appendDate` adapted |
| `Timestamp` -> `TimestampData` + `getSecs()/getInc()` | `bson_compat.h` | `Timestamp` would collide with the `BSONType::Timestamp` enumerator |
| `BSONType` gains legacy aliases `jstOID/jstNULL/RegEx/bsonTimestamp` | `bson_compat.h` | duplicate values are legal for unscoped enums |
| `BinDataType`: `bdtUUID=3`, `newUUID=4` per legacy driver + `mongo::bdtUUID`/`mongo::newUUID` constants + `operator<<` | `bson_compat.h` | previous table had UUID=4/MD5=5 conflicting with legacy 3/4 semantics |
| `BSONElement`: `type()` returns `BSONType` (legacy) via `toBSONType()`; `nativeType()` for bsoncxx | `bson_compat.h` | legacy switch statements depend on this |
| `BSONElement` adds: `valuestr/valuestrsize`, `_numberInt/_numberLong/_numberDouble/_numberDecimal`, `Int/safeNumberLong/numberDouble/numberInt/numberDecimal/boolean`, `binDataType/binData(len)`, `__oid/dbRefOid/dbRefNamespace`, `timestamp/timestampInc/timestampTime`, `Date/date`, `regexFlags`, `codeWScopeObject`, `toString(bool)`, array elements get positional keys, `_eoo` sentinel for default-constructed elements | `bson_compat.h` | full legacy accessor surface used by BsonUtils/HexUtils/Notifier |
| `BSONObj`: `markAsArray()/isArray()` (Robo 3T extension), `getObjectField(std::string)` | `bson_compat.h` | BsonUtils::jsonString relies on markAsArray semantics |
| `StringBuilder` class (stream-like string) + `operator<<` for `OID`, `BinDataType` | `bson_compat.h` | BsonUtils/JsonPrepareThread/dbshell |
| `toHexLower(const void*, int)`, hex/binary shim fixes | `bson_compat.cpp`, `mongo/util/hex.h` | HexUtils |
| `base64::encode(ostream&, data, len)` real implementation (+ string overload) | `mongo/util/base64.h` | was a no-op stub |
| `pcrecpp::RE` implemented over `std::regex` with PCRE->std rewrite translation (`\1` -> `$1`) | `pcrecpp.h` | HexUtils UUID normalization, ScriptEngine statement rewriting |
| `str::escape` real implementation | `mongo/util/str.h` | JSON string escaping |
| `LogSeverity::toStringData()` | `mongo/logger/log_severity.h` | Logger.cpp log prefixes |
| `HostAndPort::operator<<` | `mongo/util/net/hostandport.h` | MongoServer replica-set error message |
| removed `Scope::getObjectField_stub_unused` stray definition | `scripting_engine_shim.cpp` | compile error |
| `mongo::tojson` call replaced with `BSONObj::json()` | `OutputItemContentWidget.cpp` | legacy free function no longer exists |
| `#include <sstream>` added where streams are used | `App.cpp`, `BsonUtils.cpp`, `Logger.cpp` | MSVC requires it |
| `strtol(e.fieldName().c_str(), ...)`, DBRef via `dbRefOid()/dbRefNamespace()`, BinData via `binData(len)` | `BsonUtils.cpp` | adapted to shim API |
| **Link fix**: `robomongo_ssh` -> `ssh` (target is `add_library(ssh ...)`; `robomongo_ssh.lib` never existed -> `LNK1181`) | `src/robomongo/CMakeLists.txt` (2 places) | link stage reached for the first time |

Remaining: re-run configure+build (`20261204d` in flight) to confirm `robo3t.exe` links.

---

## Phase 2 link success (2026-12-04 01:25) - `robo3t.exe` built

| Iteration | Result | Root cause found |
|-----------|--------|------------------|
| `20261204d` | LNK1120 (23 unresolved) | `ssh.lib` winsock symbols (`ws2_32` missing); `mongo::sslGlobalParams`/`shellGlobalParams` had no definitions; `toHexLower/fromHex` unresolved |
| `20261204e` | C2084 duplicate + C2146 | `bson_compat.cpp` had a duplicated `toHexLower` body; globals defined without including `ssl_options.h` |
| `20261204f` | LNK1120 (2 unresolved) | `mongo::fromHex` / `mongo::toHexLower(void const*, int)` still missing — declared `inline` in the header but defined in `bson_compat.cpp`; MSVC inlined the entire chain into the unused `digestToString` and emitted **no symbol** |
| `20261204g` | **`BUILD_EXIT=0`** | Removed `inline` from the four out-of-line declarations (definitions live in `bson_compat.cpp`); `ssh` target links `ws2_32`; shim globals defined in `bson_compat.cpp` / `shell_utils.cpp` |

Fixes after `d10af8f3`:
- `bson_compat.h`: `inline` removed from `toHexLower(std::string)` / `fromHex` / `toHexLower(void*, int)` / `digestToString` declarations (with comment explaining the MSVC COMDAT emission trap)
- `bson_compat.cpp`: include `mongo/util/net/ssl_options.h` before defining `sslGlobalParams` / `serverGlobalParams`
- `ssh/CMakeLists.txt`: `ws2_32` added (winsock2 import symbols in `ssh.obj`)

`robo3t.exe` dependencies (dumpbin /dependents): bsoncxx DLL, libssh2, Qt5 Network/Widgets/Gui/Core, VC runtime — expected set for windeployqt at Phase 5.

---

## MongoAdapter integration slice 1 (2026-12-04 03:30) — bridge + real-server validation
| Item | Detail |
|------|--------|
| Goal | Task #5: make `MongoAdapter` (mongocxx) a real, consumed component instead of dead code |
| Discovery | `MongoAdapter.cpp` was **not** in `ADAPTER_SOURCES` and `MongoAdapter.h` did not exist — the file had never compiled; `IMongoAdapter.h` also had never been compiled |
| Fixes (adapter) | `MongoAdapter.h` created (Impl pimpl); `Result<void>` explicit specialization (`std::optional<void>` is ill-formed); `Document` reworked — the owned buffer is a `std::optional<value>` and `view()` resolves from the current owner (a stored member view would dangle after copy); `arrayFilters` is `std::vector<Document>`; `insertOne` returns `Result<UpdateResult>` per the interface; `bson_value::view` includes added |
| Fixes (mongocxx 4.4 API) | filter is a positional `find` argument; `hint` is `mongocxx::hint`; index options travel as a plain document (`create_index(view_or_value, view_or_value)`), `dropIndex` via `collection.indexes().drop_one()`; `explain` implemented as the `explain` command wrapper; typed field helpers with defaults replace `value_or` on types (4.x types carry `.value`); `to_string()` on string_view → `std::string(...)`; `mongocxx::v_noabi::instance`; ping `ok` accepted as double/int32/bool |
| Build | `robomongo_adapters.lib` 4 124 770 bytes with `MongoAdapter.obj` included |
| Bridge | `MongoWorker`: `buildConnectParams()` (URI assembly incl. IPv6 brackets, primary credential + mechanism, TLS options), `ensureMongoAdapter()` (lazy connect, warn-and-fallback on failure, **SSH-tunnelled connections excluded** until SshTunnelWorker integration), `getDatabaseNamesSafe()` prefers `adapter->listDatabases()`, falls back to the legacy driver |
| Validation | New smoke test `mongo_adapter_smoke.cpp` (connect/listDatabases/insert/find/update/delete/disconnect), script `build-scripts/build-adapter-smoke.ps1`; **ALL PASS on real servers**: MongoDB 4.2 (rmg-smoke-42:27142), 8.0 (rmg-smoke-80:27180), 9.0 (rmg-smoke-90:27190); scratch DB dropped afterwards |
| Final build | `robo3t.exe` 2 523 136 bytes, `BUILD_EXIT=0` (`build-robo3t-20261204l.log`) — the GUI now ships with a working mongocxx bridge |
| Isolation | Test containers are separate from the running `truinfrastructure-mongodb-1` on 27017 (untouched) |

---

## MongoAdapter integration slice 2 (2026-12-04 03:45) — LoadCollectionNames

| Item | Detail |
|------|--------|
| Change | `MongoWorker::handle(LoadCollectionNamesRequest)`: `adapter->listCollections()` preferred, legacy `getCollectionNamesWithDbname` fallback; names assembled as full `db.collection` namespaces and sorted, matching legacy output; stats stay skipped (legacy comment rationale) |
| Smoke | Extended with two `listCollections` checks; **ALL PASS on 4.2 / 8.0 / 9.0** (scratch DB dropped after each run) |
| Build | `robo3t.exe` `BUILD_EXIT=0`, 2 525 184 bytes (`build-robo3t-20261204m.log`) |
| Commit | `10cb630c` |

## MongoAdapter integration slice 2b (2026-12-04 03:58) — EstablishConnection server info

| Item | Detail |
|------|--------|
| Change | `handle(EstablishConnectionRequest)`: version/storage-engine sourced from the adapter (`getConnectionInfo()->serverStatus`, `runCommand(serverStatus)`) when the bridge is connected; the legacy client fills any missing field as fallback — one fewer legacy roundtrip per connection |
| Validation | Adapter smoke re-run ALL PASS on 4.2/8.0/9.0; `robo3t.exe` links clean — 2 527 744 bytes, `BUILD_EXIT=0` (`build-robo3t-20261204p.log`) |
| Commit | `8bbd9550` |

## MongoAdapter integration slice 3 (2026-12-04 04:15) — SSH-tunnelled single servers

| Item | Detail |
|------|--------|
| Change | `App::continueOpenServer` already rewrites the `ConnectionSettings` clone that `MongoWorker` receives to the tunnel's local endpoint (`127.0.0.1:<localport>`), so the adapter can dial it like any other single server. The SSH gate in `ensureMongoAdapter()` narrowed to replica sets only (an SSH-tunnelled replica set keeps member host names only the legacy `DBClientReplicaSet` resolves) |
| Commit | `89592a3e` |

## MongoAdapter integration slice 4 (2026-12-04 04:20) — LoadCollectionIndexesRequest

| Item | Detail |
|------|--------|
| Change | `adapters::IndexInfo` gains `background` (read from the index view); `handle(LoadCollectionIndexesRequest)` prefers `adapter->listIndexes()` and converts to the `Robomongo::IndexInfo` UI model (keys/weights rendered as relaxed Extended JSON, matching legacy TenGen output); legacy `getIndexes()` fallback |
| Smoke | Extended with `listIndexes` checks (default `_id_` index, key spec present); **ALL PASS on 4.2 / 5.0 / 6.0 / 7.0 / 8.0 / 9.0** |
| Commit | `a4b04d78` |

## MongoAdapter integration slice 5 (2026-12-04 04:30) — insert/remove document requests

| Item | Detail |
|------|--------|
| Change | `handle(InsertDocumentRequest)`: plain inserts through `adapter->insertOne()`; overwrite (`saveDocument`, upsert by `_id`) stays legacy (adapter lacks an upsert helper); `handle(RemoveDocumentRequest)`: `deleteOne`/`deleteMany` by remove count; both fall back to legacy with a warning log |
| Validation | Adapter smoke re-run ALL PASS on all six server versions; scratch DBs dropped; `robo3t.exe` links clean — 2 541 056 bytes, `BUILD_EXIT=0` (`build-robo3t-20261204t.log`) |
| Commit | `f4edb545` |

---

## Phase 2 — ShellAdapter Integration (2026-12-04) ✓

### Root Causes Investigated & Fixed

1. **ShellAdapter `createSession` timeout**
   - **Symptom**: Smoke test failed with "Timed out waiting for response from mongosh process"
   - **Evidence**: `shell_adapter_debug.log` showed process started (PID 20824) but no "SYS ready" frame received
   - **Root Cause**: `NODE_OPTIONS=--unbuffered` is rejected by Node.js 22.x (exit code 9), killing bridge before SYS ready
   - **Fix**: Removed `NODE_OPTIONS` injection from ShellAdapter.cpp; node pipes are already unbuffered at fd level

2. **`waitForResponse()` mutex deadlock**
   - **Symptom**: process started, buffer empty, no stdout data delivered
   - **Evidence**: QProcess signals not delivered when mutex held across blocking `eventLoop.exec()`
   - **Root Cause**: `std::unique_lock<std::mutex> lock(proc.mutex)` held during entire waitForResponse, including event loop
   - **Fix**: Reset response state under lock, then release before entering event loop; use QTimer polling with 4-arg connect

3. **bridge.js JSON parsing error**
   - **Symptom**: "malformed request frame" errors in stdout
   - **Evidence**: `RES {"id":1,...ok":false,"error":{"category":"serialization"...}` 
   - **Root Cause**: bridge.js `waitForFirstRequest()` and `mainLoop()` called `JSON.parse(trimmed)` on "REQ {...}" lines
   - **Fix**: Added check for "REQ " prefix before parsing; parse `trimmed.slice(4)`

4. **Qt5 signal overload ambiguity**
   - **Symptom**: `QObject::connect` template errors for `QTimer::timeout`
   - **Root Cause**: `timeout()` has overloads: `void()` and `void(int)`; 2-arg connect ambiguous
   - **Fix**: Use 4-arg connect: `QObject::connect(&pollTimer, &QTimer::timeout, &eventLoop, [&]() { ... })`

### Build Commands

```powershell
# Recompile adapters
cmake --build D:\dev\robomongo-build --config Release --target robomongo_adapters

# Rebuild smoke test
. D:\MyProjects\robomongo\build-scripts\setup-msvc.ps1
cl.exe /nologo /std:c++17 /EHsc /MD /utf-8 `
    /I "D:\MyProjects\robomongo\src\robomongo\core\adapters" `
    /I "D:\dev\robomongo-build\vcpkg_installed\x64-windows\include" `
    ...
```

### Smoke Test Results

```
MongoDB 4.2.24: ALL PASS (11/11)
MongoDB 5.0.33: ALL PASS (11/11)
MongoDB 6.0.28: ALL PASS (11/11)
MongoDB 7.0.48: ALL PASS (11/11)
MongoDB 8.0.38: ALL PASS (11/11)
MongoDB 9.0.8:  ALL PASS (11/11)
```

