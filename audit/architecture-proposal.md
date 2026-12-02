# Architecture Proposal — Robo 3T Modernization

**Date:** 2026-12-02  
**Status:** Draft for Phase 0 review  
**Basis:** Repository audit, feasibility probes, risk assessment

---

## Target Architecture (Logical)

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        PRESENTATION LAYER (Qt 6)                            │
│  MainWindow │ ExplorerWidget │ WorkAreaTabWidget │ Dialogs │ Settings UI   │
│  ◄──────────► GuiRegistry (icons/fonts)  ◄──────────► AppStyle (themes)    │
└────────────────────────────────┬────────────────────────────────────────────┘
                                 │ Interface: IDatabaseService, IShellService, IConnectionService
                                 ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                      APPLICATION SERVICES LAYER                             │
│  ConnectionService │ DatabaseExplorerService │ DocumentService              │
│  IndexService │ AggregationService │ ImportExportService │ SettingsService │
│  ◄──────────► EventBus (Qt) ◄──────────► CancellationToken / Progress       │
└────────────────────────────────┬────────────────────────────────────────────┘
                                 │ Interface: IMongoAdapter, IShellAdapter, ICredentialStore
                                 ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                         ADAPTER LAYER (Core Interfaces)                     │
│  ┌─────────────────────┐  ┌─────────────────────┐  ┌─────────────────────┐  │
│  │   MongoDB Adapter   │  │    Shell Adapter    │  │   Platform Adapter  │  │
│  │  (mongocxx wrapper) │  │  (mongosh IPC)      │  │  (DPAPI, SSH, FS)   │  │
│  └─────────────────────┘  └─────────────────────┘  └─────────────────────┘  │
└────────────────────────────────┬────────────────────────────────────────────┘
                                 │ External Dependencies
                                 ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                        EXTERNAL RUNTIMES / SERVICES                         │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐    │
│  │  MongoDB     │  │  mongosh     │  │  Windows     │  │  libssh2 /   │    │
│  │  (4.2 - 8.x) │  │  (bundled)   │  │  DPAPI       │  │  OpenSSL     │    │
│  └──────────────┘  └──────────────┘  └──────────────┘  └──────────────┘    │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## Key Architectural Decisions

### 1. MongoDB Driver: **mongocxx (official C++ driver) + bsoncxx**

**Rationale:**
- Official MongoDB-supported driver for C++
- Supports MongoDB 4.2+ (current: 3.8+ for server 4.2+)
- Modern C++17 API, header-only bsoncxx for BSON
- Connection pooling, topology management, TLS, auth built-in
- Apache-2.0 license (compatible)
- Windows binary distribution via vcpkg/Conan or source build

**Version:** Pin to latest compatible with MongoDB 8.x (e.g., mongocxx 3.8.x / bsoncxx 3.8.x)

**Integration:** Wrap in `MongoAdapter` implementing `IMongoAdapter`:
```cpp
class IMongoAdapter {
    virtual Result<ConnectionInfo> connect(const ConnectionParams&) = 0;
    virtual Result<DatabaseList> listDatabases() = 0;
    virtual Result<CollectionList> listCollections(const Namespace&) = 0;
    virtual Result<Cursor> find(const Query&) = 0;
    virtual Result<Document> insertOne(const Namespace&, const Document&) = 0;
    virtual Result<Document> updateOne(const Namespace&, const Filter&, const Update&) = 0;
    virtual Result<DeleteResult> deleteOne(const Namespace&, const Filter&) = 0;
    virtual Result<Cursor> aggregate(const Namespace&, const Pipeline&) = 0;
    virtual Result<ExplainResult> explain(const Query&) = 0;
    virtual Result<IndexList> listIndexes(const Namespace&) = 0;
    virtual Result<IndexResult> createIndex(const Namespace&, const IndexSpec&) = 0;
    virtual Result<void> dropIndex(const Namespace&, const StringView&) = 0;
    virtual Result<ServerStatus> getServerStatus() = 0;
    virtual CapabilitySet getCapabilities() = 0; // version + feature detection
    virtual void disconnect() = 0;
};
```

**Legacy driver removal:** Delete `core/mongodb/`, `shell/bson/`, `core/engine/ScriptEngine.cpp`, `src/robomongo/shell/`.

---

### 2. Shell: **mongosh child process + JSON Lines IPC**

**Rationale:**
- Proven feasible (Phase 0 probes)
- Process isolation = security, crash containment, version independence
- No Node.js embedding complexity
- Bundled mongosh ensures version pinning
- Canonical EJSON preserves BSON type fidelity

**Protocol:** JSON Lines (NDJSON) over stdin/stdout
- Request: `{"id": "uuid", "op": "auth|eval|command|quit", "sessionId": "...", "payload": {...}}`
- Response: `{"id": "uuid", "sessionId": "...", "ok": true, "value": <EJSON>, "typename": "..."}`
- Error: `{"id": "uuid", "ok": false, "error": "...", "name": "...", "code": 18}`

**Integration:** `ShellProcessAdapter` implementing `IShellAdapter`:
```cpp
class IShellAdapter {
    virtual Result<ShellSession> createSession(const ConnectionParams&) = 0;
    virtual Result<EJSONValue> execute(ShellSessionId, const QString& code, bool canonical = true) = 0;
    virtual Result<void> cancel(ShellSessionId) = 0;
    virtual Result<void> close(ShellSessionId) = 0;
    virtual QStringList getHistory(ShellSessionId) = 0;
};
```

**Session model:** One mongosh process per shell tab (simple, matches UX). Process pool optional optimization.

**Credential hand-off:** `auth` op via stdin (never CLI args); password from DPAPI → stdin at connect time.

---

### 3. Qt Version: **Qt 6.5+ LTS (6.5 or 6.8)**

**Rationale:**
- Qt 5.12.8 EOL Nov 2023 — no security updates
- Qt 6.5 LTS supported until 2026+; Qt 6.8 LTS 2024-2027
- Modern C++17/20 APIs, better Windows 11 support
- WebEngine based on newer Chromium (security)
- QScintilla 2.14+ supports Qt6

**Migration effort:** Moderate
- `QString`/`QByteArray` changes (implicit sharing removed)
- Signals/slots: `QOverload` → `&Class::signal` syntax
- `QVariant` → `QMetaType` changes
- WebEngine: `QWebEngineView` similar but different module (`Qt6::WebEngineWidgets`)
- `QSettings` format changes (INI vs registry)

**Fallback:** If Qt6 migration proves too disruptive in Phase 1, **Qt 5.15 commercial LTS** (paid) or **Qt 5.15 open source** (LGPL, community patches) — but Qt 5.15 EOL 2025.

**Decision gate:** Phase 1 PoC must compile core app (MainWindow, Explorer, Editor) on Qt6.

---

### 4. C++ Standard: **C++20 (MSVC /std:c++20)**

**Rationale:**
- mongocxx 3.8+ requires C++17 minimum; C++20 enables coroutines, concepts, ranges
- MSVC 14.39 (VS2022 17.9+) has full C++20 support
- Qt6 built with C++17/20
- Future-proofs codebase

**Migration:** Update `CMAKE_CXX_STANDARD` to 20; use `std::format`, `std::expected`, coroutines for async.

---

### 5. Dependency Management: **vcpkg (manifest mode) + CMake FetchContent**

**Rationale:**
- Reproducible, version-pinned dependencies
- Windows-first, integrates with VS/CMake
- Supports Qt6, mongocxx, bsoncxx, OpenSSL3, libssh2, GoogleTest, QScintilla
- Manifest (`vcpkg.json`) commits exact versions

**Manifest example:**
```json
{
  "name": "robomongo",
  "version": "2.0.0",
  "dependencies": [
    "qt6-base", "qt6-webengine", "qt6-svg",
    "mongocxx", "bsoncxx",
    "openssl3",
    "libssh2",
    "qscintilla2-qt6",
    "gtest",
    "fmt"
  ],
  "overrides": [
    { "name": "qt6-base", "version": "6.5.3" }
  ]
}
```

**Build:** `cmake -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake ...`

---

### 6. Credential Storage: **Windows DPAPI (CryptProtectData / CryptUnprotectData)**

**Rationale:**
- OS-backed, per-user, per-machine encryption
- No key management (keys derived from user credentials)
- Used by Chrome, VS Code, Windows Credential Manager
- Simple API: `DATA_BLOB` in/out

**Migration:**
- On first run after upgrade, detect `robo3t.key` + `SimpleCrypt` entries
- Decrypt with old key (if readable) → re-encrypt with DPAPI → store new format
- Mark migrated in settings JSON (`"credentialVersion": 2`)
- Delete `robo3t.key` after successful migration

**Format:**
```json
{
  "connections": [{
    "uuid": "...",
    "credentials": [{
      "userName": "admin",
      "userPasswordEncrypted": "DPAPI_BASE64_BLOB",
      "databaseName": "admin",
      "mechanism": "SCRAM-SHA-256"
    }]
  }],
  "credentialVersion": 2
}
```

---

### 7. BSON/JSON Strategy: **bsoncxx + Canonical Extended JSON**

**Requirements:**
- No precision loss for Int64, Decimal128, Date, Timestamp
- Binary subtype preservation (0x00 generic, 0x04 UUID)
- Regex, MinKey, MaxKey, DBRef, ObjectId round-trip
- UI receives typed QVariant / JSON for display

**Implementation:**
- Driver returns `bsoncxx::document::view`
- `BsonConverter::toVariant(doc)` → `QVariantMap` with type tags
- `BsonConverter::toCanonicalJson(doc)` → `QString` (for shell output)
- `BsonConverter::fromJson(QString)` → `bsoncxx::document::value` (for query input)

**Type mapping:**
| BSON Type | C++ Representation | UI Display | JSON (Canonical) |
|-----------|-------------------|------------|------------------|
| Int32 | `int32_t` | `42` | `42` |
| Int64 | `int64_t` | `9223372036854775807` | `{"$numberLong": "..."}` |
| Double | `double` | `3.14` | `3.14` |
| Decimal128 | `bsoncxx::decimal128` | `1.23E+10` | `{"$numberDecimal": "..."}` |
| Date | `int64_t` (ms since epoch) | `ISODate("...")` | `{"$date": {"$numberLong": "..."}}` |
| Timestamp | `bsoncxx::timestamp` | `Timestamp(t, i)` | `{"$timestamp": {"t": ..., "i": ...}}` |
| Binary | `std::vector<uint8_t>` + subtype | `BinData(0x00, "base64")` | `{"$binary": {"base64": "...", "subType": "00"}}` |
| ObjectId | `bsoncxx::oid` | `ObjectId("...")` | `{"$oid": "..."}` |
| Regex | `bsoncxx::regex` | `/pattern/flags` | `{"$regularExpression": {...}}` |
| MinKey/MaxKey | sentinel types | `MinKey`, `MaxKey` | `{"$minKey": 1}`, `{"$maxKey": 1}` |
| DBRef | manual (deprecated) | `DBRef(ns, id, db)` | `{"$ref": "...", "$id": ..., "$db": "..."}` |

---

### 8. Capability Detection (Version/Feature Gating)

**Strategy:** Don't parse version strings. Use server-reported capabilities.

```cpp
struct CapabilitySet {
    bool supportsAggregationPipeline = false;
    bool supportsTransactions = false;
    bool supportsChangeStreams = false;
    bool supportsShardedTransactions = false;
    bool supportsSCRAMSHA256 = false;
    bool supportsTLS13 = false;
    // ... feature flags
    int maxWireVersion = 0;
    int minWireVersion = 0;
};

CapabilitySet detectCapabilities(const IMongoAdapter& adapter) {
    auto hello = adapter.runCommand({{"hello", 1}});
    // Parse hello.isMaster, hello.maxWireVersion, hello.features
    // Also run buildInfo for version display
}
```

**UI gating:** Disable features not in `CapabilitySet` (e.g., no Transactions button on 4.0).

---

### 9. Branding Configuration (Future-Rename Ready)

**Centralized in:** `cmake/BrandConfig.cmake` + `src/robomongo/core/Branding.h`

```cmake
# cmake/BrandConfig.cmake
set(PRODUCT_DISPLAY_NAME "Robo 3T" CACHE STRING "UI display name")
set(PRODUCT_EXECUTABLE_NAME "robo3t" CACHE STRING "Binary name")
set(PRODUCT_APP_ID "com.robomongo.robo3t" CACHE STRING "Settings registry key / AppUserModelId")
set(PRODUCT_INSTALLER_NAME "Robo 3T" CACHE STRING "NSIS installer display name")
set(PRODUCT_PUBLISHER "Robo 3T Contributors" CACHE STRING "Code signing publisher")
set(PRODUCT_URL "https://github.com/d3m1n/robomongo" CACHE STRING "Website URL")
set(PRODUCT_UPDATE_URL "https://updates.robomongo.org" CACHE STRING "Update check URL")
set(PRODUCT_ICON_RESOURCE ":/icons/robomongo.ico" CACHE STRING "Icon resource path")
```

**Injected via:** `target_compile_definitions()` → `Branding.h` constants → `SettingsManager` paths → `MainWindow` titles → NSIS script.

**Settings directory:** `%APPDATA%/${PRODUCT_APP_ID}/${PROJECT_VERSION_SHORT}/` (e.g., `%APPDATA%/com.robomongo.robo3t/2.0/`)

---

### 10. Packaging: **NSIS Installer + Portable ZIP (CPack)**

**Installer features:**
- Per-user or per-machine install (NSIS `RequestExecutionLevel user|admin`)
- Qt `windeployqt` automation + manual staging (mongosh, OpenSSL, libssh2)
- Start Menu + Desktop shortcuts (configurable)
- File associations (`.js` → shell tab? `.json` → import?)
- Uninstaller (clean settings optional)
- **Signed** (if cert available) — Authenticode + timestamp

**Portable ZIP:**
- Same staged directory as installer, zipped
- `qt.conf` with `Paths/Prefix = .`
- No registry writes; settings in `.3T/robo-3t/` next to exe

**SBOM:** Generate via `cyclonedx` or `syft` at package time.

---

## Migration Strategy (Legacy → Modern)

### Phase 1: Adapter Interfaces + Prototypes
1. Define `IMongoAdapter`, `IShellAdapter`, `ICredentialStore` in `core/adapters/`
2. Build mongocxx vertical slice (connect, CRUD, TLS, auth)
3. Build mongosh IPC bridge (auth, eval, quit, EJSON round-trip)
4. Qt6 hello world + QScintilla + WebEngine compile test
5. NSIS installer prototype with staged deps

### Phase 2: Foundation
1. Implement `DpapiCredentialStore` + migration from `SimpleCrypt`
2. Implement `SettingsService` with versioned JSON schema + migration
3. Build CMake + vcpkg manifest + CI pipeline
4. Single-instance mutex, structured logging, redaction
5. Unit test infrastructure (GoogleTest + Qt Test)

### Phase 3: Database Adapter
1. Implement `MongoAdapter` (mongocxx wrapper) with full `IMongoAdapter`
2. Capability detection + version gating
3. BSON converter (bsoncxx ↔ QVariant/JSON) + round-trip tests
4. Migrate all `MongoEvents` → `DatabaseExplorerService` + `DocumentService` using adapter
5. Integration tests against 4.2, 5.0, 6.0, 7.0, 8.0 (standalone + RS)

### Phase 4: Shell Adapter
1. Implement `ShellProcessAdapter` (mongosh IPC) with full `IShellAdapter`
2. Shell tab UI → `ShellProcessAdapter` (replace `ScriptWidget` internals)
3. History, cancellation, multi-tab, error mapping
4. E2E tests: shell tab + 4.2 + 8.0

### Phase 5: Windows Productization
1. Finalize installer (NSIS) + portable ZIP
2. Clean Win10/11 VM test matrix (install, run, connect, shell, uninstall, upgrade)
3. Branding config, update checker (signed), SBOM, licenses
4. SHA-256 checksums, (optional) Authenticode sign

### Phase 6: Release Candidate
1. Full test matrix execution
2. Exploratory testing, defect triage
3. Changelog, release notes, compatibility matrix
4. Draft GitHub Release

---

## Open Decisions for Maintainer Review

| Decision | Options | Recommendation |
|----------|---------|----------------|
| Qt version | Qt 6.5 LTS vs Qt 5.15 commercial vs Qt 5.15 open source | **Qt 6.5 LTS** — long-term viability; prototype in Phase 1 |
| mongosh bundling | Bundle vs system install | **Bundle** — version pin, offline, no PATH issues |
| Shell process model | One process per tab vs pooled | **One per tab** — simpler, matches UX; pool later if needed |
| TLS cert validation | Strict by default vs legacy compat | **Strict** — `allowInvalidCertificates` opt-in with warning |
| SSH key formats | Ed25519 required? | **Yes** — upgrade libssh2 to 1.11.x |
| Import/Export | Rewrite now or defer? | **Rewrite in Phase 3** — uses bsoncxx + driver cursors |
| Linux/macOS | Out of scope v1? | **Yes** — Windows-only v1; architecture supports multi-platform |
| Auto-update | Implement now? | **No** — signed update metadata only; full auto-update v2 |
| Telemetry | Opt-in diagnostics? | **No telemetry v1** — per privacy requirements |

---

## Estimated Effort (Person-Weeks)

| Phase | Workstream | Estimate |
|-------|------------|----------|
| 1 | Feasibility prototypes (4 parallel) | 3-4 |
| 2 | Foundation (build, deps, CI, tests, crypto, settings) | 4-5 |
| 3 | Database adapter + integration tests | 5-6 |
| 4 | Shell adapter + E2E tests | 3-4 |
| 5 | Windows packaging + clean VM validation | 2-3 |
| 6 | Release candidate + full test matrix | 2-3 |
| 7 | Release prep + Draft Release | 1 |
| **Total** | | **20-26 weeks** |

**Parallelization:** Phase 1 prototypes parallel; Phase 3/4 can overlap after adapters defined; Phase 5 after Phase 3 core works.

---

## Conclusion

The proposed architecture **cleanly separates concerns**, **eliminates all legacy MongoDB fork dependencies**, **uses official supported components** (mongocxx, mongosh, Qt6), and **preserves the Robo 3T UX**. Critical risks (driver build, SSPL license, credential crypto, mongosh IPC) have been **validated via prototypes** in Phase 0.

**Recommendation:** Approve architecture and proceed to Phase 1 with four parallel prototypes.