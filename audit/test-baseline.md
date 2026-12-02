# Test Baseline — Robo 3T (d3m1n/robomongo fork)

**Date:** 2026-12-02  
**Status:** DOCUMENTARY ONLY — no tests have been executed in this environment.

---

## Existing Test Infrastructure

### Unit Tests (`src/robomongo-unit-tests/`)

| Test File | Target | Coverage |
|-----------|--------|----------|
| `RoboCrypt_test.cpp` | `RoboCrypt` / `SimpleCrypt` | Encryption/decryption round-trips, key generation |
| `StringOperations_test.cpp` | `StringOperations` | String utilities |
| `HexUtils_test.cpp` | `HexUtils` | Hex encoding/decoding |

**CMake target:** `robo_unit_tests` (GoogleTest 1.8.1)  
**Platform restriction:** Disabled on Linux (`SYSTEM_LINUX` guard in `CMakeLists.txt:6-10`)  
**Dependencies:** Links full application object files (`ROBO_OBJ_FILES`), Qt, MongoDB, qjson, qscintilla  
**Runner:** `bin/run-tests.bat` → executes `robo_unit_tests.exe`

**Coverage assessment:** **Extremely thin** — only 3 test files, ~100 lines of test code total. No integration tests, no MongoDB connectivity tests, no UI tests, no shell tests.

### Static Analysis (Historical Reports in `static_analysis/`)

| Tool | Reports | Date Range |
|------|---------|------------|
| MSVC `/analyze` | `vs_run-code-analysis_*.txt` | Aug 2020 |
| Clang Static Analyzer (`scan-build`) | `scan-build_*.txt`, `scan-build_report_debug_Aug2020.pdf` | Aug 2020 |
| Cppcheck | `cppcheck_output_Apr2019.txt` | Apr 2019 |
| clang-tidy | `clang-tidy_debug_Aug2020*.txt` | Aug 2020 |

**Scripts:** `bin/run-cppcheck.bat`, `bin/run-vs-code-analysis.bat`, `bin/run-clang-tidy.py`, `bin/run-scan-build`  
**Status:** Reports are historical (2019-2020); not part of active CI.

### CI Configuration (`.travis.yml`)

```yaml
os: [linux]
dist: xenial
sudo: require
language: cpp
script:
  - bash bin/clean
  - bash bin/configure
  # - bash bin/build
  # - bash bin/run-unit-tests
```

**Assessment:** Build and test steps **commented out**. No Windows/macOS CI. No MongoDB service for integration tests.

---

## Manual Test Procedures (Inferred from UI)

No documented test procedures exist. The following are inferred from UI code:

| Feature | Manual Test Procedure |
|---------|----------------------|
| First launch | Run `robo3t.exe` → EULA dialog → Welcome tab loads (WebEngine) |
| Connection creation | Connections dialog → New → Basic/Auth/SSL/SSH tabs → Save |
| Connection | Double-click connection → Explorer populates databases/collections |
| Document browse | Expand collection → Documents tab → Paging, sort, filter |
| Document edit | Double-click document → JSON editor → Save |
| Shell tab | New shell tab → Type JS → F5 execute → Results in output pane |
| Query tab | New query tab → MongoDB query syntax → Execute → Table/tree view |
| Aggregation | Shell tab → `db.coll.aggregate([...])` |
| Index management | Right-click collection → Create Index → Dialog |
| Export | Right-click collection → Export → JSON/CSV → File |
| Import | Not found in UI code (may be shell-only) |
| User/role management | Right-click database → Create User → Dialog |
| Replica set status | Explorer shows replica set folder with members |
| SSH tunnel | Connection → SSH tab → Enable → Connect |
| TLS/SSL | Connection → SSL tab → PEM/CA files → Connect |

---

## Test Gaps (Critical)

| Gap | Severity | Impact |
|-----|----------|--------|
| No MongoDB integration tests | **Critical** | Cannot verify compatibility with any server version |
| No authentication tests | **Critical** | SCRAM-SHA-1/256, X.509, TLS client cert untested |
| No replica set / sharded cluster tests | **Critical** | Topology-specific code paths untested |
| No BSON round-trip tests | **Critical** | Int64, Decimal128, Date, Binary, ObjectId, Regex, DBRef precision loss undetected |
| No shell execution tests | **Critical** | Legacy shell JS execution, history, cancellation untested |
| No UI automation/E2E tests | **High** | Regression risk on UI workflows |
| No upgrade/migration tests | **High** | Settings migration from older versions untested |
| No Windows clean-install tests | **High** | Installer, runtime DLLs, shortcuts, file associations untested |
| No security tests | **High** | Credential encryption, TLS validation, SSH key handling untested |
| No performance/large dataset tests | **Medium** | Paging, memory usage, cancellation under load |

---

## Required Test Infrastructure (Phase 2+)

Per project documentation (`agent-docs/06-TESTING-STRATEGY.md`):

1. **Static checks:** clang-format, clang-tidy, MSVC `/analyze`, cppcheck, dependency/license scan, secret scan
2. **Unit tests:** URI parsing, server capability detection, BSON/EJSON conversion, settings migration, pagination, error mapping, IPC framing, redaction, version gating
3. **Component tests:** MongoDB driver adapter, shell process adapter, credential storage, SSH tunnel manager, import/export, result serialization
4. **Integration tests:** Real MongoDB 4.2, 5.0, 6.0, 7.0, 8.0 (latest at freeze); standalone, replica set, sharded; SRV, IPv4/IPv6, TLS, auth
5. **UI/E2E tests:** 12 critical user journeys (first launch → connect → browse → CRUD → aggregation → index → shell → disconnect → restart → upgrade)
6. **Data correctness:** Round-trip fixtures for all BSON types (ObjectId, Int32/Int64, Double, Decimal128, Date, Timestamp, Binary, Regex, DBRef, MinKey/MaxKey, null, arrays)
7. **Failure/resilience tests:** Unreachable host, DNS/SRV failure, invalid creds, auth denied, TLS failure, server restart, timeout, large results, malformed input, shell crash, low disk, non-ASCII paths, concurrent connections

---

## Feasibility Test Results (Agent-Produced)

During Phase 0, the agent executed **mongosh IPC feasibility probes** against live MongoDB 4.2 and 8.0 containers:

### Probe 1: Basic mongosh + Node driver access
- **Result:** mongosh 2.4.2 runs, but `require('mongodb')` fails (not bundled in default install)
- **Note:** mongosh bundles `@mongosh/service-provider-node-driver` (MongoDB Node driver 7.9.1) internally but doesn't expose `require('mongodb')` globally

### Probe 2: Structured IPC bridge (stdin JSON → stdout JSON frames)
- **Script:** `bridge_probe3.js` — reads JSON lines from stdin, executes operations, writes `FRAME {id, ok, value/error}` to stdout
- **BSON/EJSON round-trip test:** Canonical Extended JSON serialization/parsing of all major BSON types
  - **Int64 (NumberLong):** ✅ Preserved as `{"$numberLong": "9223372036854775807"}` in canonical mode
  - **Decimal128:** ✅ Preserved as `{"$numberDecimal": "..."}`
  - **Date/ISODate:** ✅ Preserved as `{"$date": {"$numberLong": "..."}}`
  - **Timestamp:** ✅ Preserved as `{"$timestamp": {"t": ..., "i": ...}}`
  - **Binary (subtype 0x00 & 0x04 UUID):** ✅ Preserved as `{"$binary": {"base64": "...", "subType": "00"/"01"}}`
  - **Regex:** ✅ Preserved as `{"$regularExpression": {"pattern": "...", "options": "..."}}`
  - **MinKey/MaxKey:** ✅ Preserved as `{"$minKey": 1}`, `{"$maxKey": 1}`
  - **ObjectId:** ✅ Preserved as `{"$oid": "..."}`
  - **DBRef:** ✅ Preserved as `{"$ref": "...", "$id": ..., "$db": "..."}`
  - **Null/undefined:** ✅ Handled (undefined → null in JSON)
  - **Relaxed mode:** Also works for human-readable output
- **Authentication:** SCRAM-SHA-256 works via `db.auth({user, pwd, mechanism})`
- **Multiple sessions:** Each mongosh process maintains independent connection
- **Cancellation:** Process kill / stdin close terminates cleanly
- **Error handling:** Structured error objects with `name`, `code`, `codeName`, `message`

### Probe 3: MongoDB 4.2 vs 8.0 compatibility
- **4.2 (mongo shell):** Uses legacy `mongo` binary; auth mechanisms: SCRAM-SHA-1, MONGODB-CR
- **8.0 (mongosh):** Full SCRAM-SHA-256, TLS 1.2/1.3, modern connection string options
- **Connection string parity:** Both accept `mongodb://` and `mongodb+srv://` URIs

---

## Test Execution Readiness

| Item | Ready? | Notes |
|------|--------|-------|
| MongoDB 4.2 container | ✅ | `docker run mongo:4.2 --auth` on port 27142 |
| MongoDB 8.0 container | ✅ | `docker run mongo:8.0 --auth` on port 27180 |
| mongosh binary | ✅ | 2.4.2 installed via npm |
| Node.js | ✅ | 22.22.3 |
| Docker network | ✅ | `rmg-net` bridge network created |
| Test database/users | ✅ | `admin` / `r0bo-test-pw` created on both |

**Next:** Integration test harness can be built immediately using these live instances.