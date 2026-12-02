# Modernization Risks — Robo 3T (d3m1n/robomongo fork)

**Date:** 2026-12-02  
**Purpose:** Identify, assess, and propose mitigations for technical risks in modernizing to MongoDB 4.2+ with mongosh

---

## Risk Registry

| ID | Risk | Likelihood | Impact | Severity | Mitigation | Owner | Status |
|----|------|------------|--------|----------|------------|-------|--------|
| R-01 | **Legacy MongoDB driver cannot build with modern toolchain** (VS2022, Qt6, OpenSSL3) | High | Critical | **Critical** | Replace driver entirely (mongocxx); do not attempt to upgrade forked MongoDB source | DB Adapter Eng | Phase 1 PoC |
| R-02 | **SSPL license conflict** — MongoDB shell fork (SSPL-1.0) + Robo 3T (GPL-3.0) cannot be legally combined in distribution | Certain | Critical | **Critical** | Must replace MongoDB shell fork before any release; mongosh is Apache-2.0 | Legal/Arch | Phase 0 decision |
| R-03 | **Credential encryption (SimpleCrypt) is broken** — 64-bit XOR, static key in user-readable file | Certain | Critical | **Critical** | Replace with Windows DPAPI immediately (Phase 2); migrate existing credentials on first unlock | Sec Eng | Phase 2 |
| R-04 | **EOL dependencies** — OpenSSL 1.1.1f, Qt 5.12.8, libssh2 1.7.0/1.9.0 | Certain | High | **High** | Upgrade all: OpenSSL 3.2+, Qt 6.5+ LTS, libssh2 1.11.x | Build Eng | Phase 2 |
| R-05 | **mongosh IPC protocol not standardized** — no official long-running IPC API; reverse-engineered JSON Lines may break | Medium | High | **High** | Pin mongosh version; bundle with app; test against pinned version; maintain adapter layer | Shell Eng | Phase 1 PoC |
| R-06 | **BSON type fidelity loss** — legacy `mongo::fromjson` → `mongo::BSONObj` → UI vs. mongosh EJSON → bsoncxx → UI | Medium | High | **High** | Define canonical EJSON round-trip tests for ALL BSON types; use bsoncxx for parsing; validate Int64, Decimal128, Binary, Date, Timestamp, Regex, DBRef, MinKey/MaxKey | DB Adapter Eng | Phase 3 |
| R-07 | **Qt 5 → Qt 6 migration** — API breaks (QString, QVariant, signals/slots, WebEngine, QScintilla) | High | High | **High** | Prototype Qt6 build early; assess QScintilla2 Qt6 port (2.14+); consider staying on Qt 5.15 commercial LTS if Qt6 too disruptive | Qt/C++ Eng | Phase 1 PoC |
| R-08 | **Build system complexity** — CMake + object-file linking + SCons MongoDB fork + vendored deps + NSIS | High | High | **High** | Simplify: drop MongoDB fork build; use vcpkg/Conan for deps; CMake FetchContent; modern CPack | Build Eng | Phase 2 |
| R-09 | **No automated test coverage** — 3 unit tests only; no integration/E2E tests | Certain | High | **High** | Build test infrastructure from scratch (Phase 2); require tests for every change | QA Eng | Phase 2 |
| R-10 | **Settings migration** — existing `robo3t.json` (v2.0) must migrate to new schema without data loss | Medium | High | **High** | Design migration layer; test with real user configs; backup before migrate | Qt/C++ Eng | Phase 2 |
| R-11 | **Windows installer/runtime** — NSIS + Qt deploy + OpenSSL DLLs + mongosh bundle + libssh2 | Medium | High | **High** | Prototype installer early (Phase 1); test clean Win10/11 VMs; use `windeployqt` + custom staging | Build Eng | Phase 1 PoC |
| R-12 | **Shell autocomplete gap** — mongosh has no public completion API; legacy QScintilla lexer only does syntax highlight | High | Medium | **Medium** | Accept gap for v1; document; investigate `@mongosh/autocomplete` later | Shell Eng | Phase 4 |
| R-13 | **Legacy shell startup script (.mongorc) vs mongosh (.mongoshrc.js)** — behavior differences | Medium | Medium | **Medium** | Document differences; support both paths; don't auto-migrate | Shell Eng | Phase 4 |
| R-14 | **SSH key format support** — libssh2 1.7.0 (Linux) lacks Ed25519; Windows 1.9.0 has it | Medium | Medium | **Medium** | Upgrade libssh2 to 1.11.x uniformly; test Ed25519, RSA-SHA2 | Build Eng | Phase 2 |
| R-15 | **TLS global state** — legacy `sslGlobalParams` affects all connections; mongocxx uses per-client TLS | High | High | **High** | mongocxx migration solves this; verify per-connection TLS config | DB Adapter Eng | Phase 3 |
| R-16 | **Replica set / sharded cluster discovery** — legacy `DBClientReplicaSet` vs mongocxx topology | Medium | High | **High** | mongocxx has built-in topology; validate SRV + replica set + sharded | DB Adapter Eng | Phase 3 |
| R-17 | **Query/aggregation UI uses shell JS strings** — some features execute via shell not driver | Medium | High | **High** | Audit all `ExecuteScriptRequest` usages; migrate to driver APIs where possible; keep shell only for true JS | DB Adapter Eng | Phase 3 |
| R-18 | **Import/Export uses shell/legacy code** — may not handle modern Extended JSON | Medium | Medium | **Medium** | Rewrite import/export using bsoncxx + driver cursors | Qt/C++ Eng | Phase 3 |
| R-19 | **Welcome tab WebEngine** — remote content load; disabled on Linux; Qt6 WebEngine different | Low | Medium | **Medium** | Make local-first; pin Qt WebEngine version; test Qt6 | Qt/C++ Eng | Phase 5 |
| R-20 | **Update checker unsigned** — MITM risk; no signature verification | Medium | Medium | **Medium** | Implement Ed25519-signed metadata; verify before prompt | Sec Eng | Phase 5 |
| R-21 | **Single-instance enforcement missing** — concurrent runs corrupt settings/key files | Medium | Medium | **Medium** | Add `QLocalServer` mutex at startup (Phase 2) | Qt/C++ Eng | Phase 2 |
| R-22 | **Log redaction** — connection strings, passwords may appear in debug logs | Medium | Medium | **Medium** | Structured logger with redaction rules (Phase 2) | Sec Eng | Phase 2 |
| R-23 | **MongoDB version detection** — legacy version string parsing; need capability-based detection | Medium | High | **High** | Use `buildInfo` + `hello`/`ismaster` + feature flags; test 4.2, 5.0, 6.0, 7.0, 8.0 | DB Adapter Eng | Phase 3 |
| R-24 | **CI/CD pipeline from scratch** — no Windows CI, no MongoDB matrix, no release automation | Certain | High | **High** | GitHub Actions with Windows runners; MongoDB service containers; phased workflows | DevOps | Phase 2 |
| R-25 | **Staffing / knowledge transfer** — single autonomous agent; bus factor = 1 | High | High | **High** | Document all decisions in ADRs; keep code reviewable; create onboarding docs | Coordinator | Ongoing |

---

## Risk Heat Map

```
Impact
Critical │ R-01 ●  R-02 ●  R-03 ●
High     │ R-04 ●  R-05 ●  R-06 ●  R-07 ●  R-08 ●  R-09 ●  R-10 ●  R-11 ●  R-15 ●  R-16 ●  R-17 ●
Medium   │ R-12 ○  R-13 ○  R-14 ○  R-18 ○  R-19 ○  R-20 ○  R-21 ○  R-22 ○  R-23 ●
Low      │
         └───────────────────────────────── Likelihood
           Low    Medium   High   Certain
```

---

## Critical Path Risks (Must Resolve Before Phase 2)

| Risk | Why Blocking | Resolution Gate |
|------|--------------|-----------------|
| R-01 Legacy driver build | Entire app depends on MongoDB fork object files; cannot compile without it | **Phase 1 PoC:** mongocxx + bsoncxx vertical slice compiles and connects to MongoDB 4.2 |
| R-02 SSPL license | Legal blocker for any distribution | **Phase 0 decision:** Replace MongoDB shell fork (ADR) |
| R-03 Credential encryption | Security vulnerability; cannot release with known plaintext-equivalent storage | **Phase 2:** DPAPI implementation + migration test |
| R-05 mongosh IPC | Core shell replacement; if IPC fails, no shell | **Phase 1 PoC:** End-to-end shell tab with mongosh IPC against 4.2 and 8.0 |

---

## Technical Debt Inventory (Legacy Code to Replace)

| Component | Lines | Risk | Replacement |
|-----------|-------|------|-------------|
| `core/mongodb/MongoClient.cpp` | ~800 | Driver coupling, TLS global, auth legacy | mongocxx `mongocxx::pool` + `mongocxx::client` |
| `core/mongodb/MongoWorker.cpp` | ~1200 | Thread model tied to legacy driver | Async driver ops + QtConcurrent / coroutines |
| `core/mongodb/ReplicaSet.cpp` | ~400 | `DBClientReplicaSet` legacy | mongocxx topology (auto) |
| `core/engine/ScriptEngine.cpp` | ~300 | MozJS wrapper | mongosh IPC adapter |
| `shell/bson/json.cpp` | ~500 | `mongo::fromjson`/`tojson` | bsoncxx `from_json` + EJSON |
| `core/utils/SimpleCrypt.cpp` + `RoboCrypt.cpp` | ~300 | Broken crypto | Windows DPAPI (`CryptProtectData`) |
| `core/utils/BsonUtils.cpp` | ~400 | BSON → UI conversion | bsoncxx → QVariant/JSON |
| `core/events/MongoEvents.cpp` | ~1500 | Event→driver mapping | Driver adapter + command pattern |
| `gui/widgets/workarea/ScriptWidget.cpp` | ~600 | Legacy shell tab | mongosh IPC shell tab |
| `src/robomongo/shell/` (entire) | ~200 | Legacy shell build dependency | **DELETE** |

**Total legacy code to replace: ~6,500 lines across 12 major files** — significant but manageable with adapter pattern.

---

## Mitigation Strategies by Phase

### Phase 1 (Feasibility) — Prove or Kill
- **R-01:** Build mongocxx vertical slice (connect, CRUD, TLS, auth) against 4.2/8.0
- **R-05:** Build mongosh IPC bridge (proven in audit) — test multi-tab, cancellation, EJSON
- **R-07:** Qt6 hello world + QScintilla2 + WebEngine compile test
- **R-11:** NSIS installer prototype with Qt deploy + mongosh bundle

### Phase 2 (Foundation) — Infrastructure
- **R-03:** DPAPI credential store + migration
- **R-04:** Dependency pinning (vcpkg manifest), OpenSSL3, Qt6, libssh2 1.11
- **R-08:** CMake modernization, FetchContent, CPack
- **R-09:** Test infrastructure (GoogleTest, Qt Test, integration harness)
- **R-10:** Settings migration framework
- **R-21:** Single-instance mutex
- **R-22:** Structured logging + redaction
- **R-24:** GitHub Actions CI (build, unit, static)

### Phase 3 (Database) — Driver Replacement
- **R-01, R-06, R-15, R-16, R-17, R-23:** mongocxx adapter + capability detection + BSON fidelity tests

### Phase 4 (Shell) — mongosh Integration
- **R-05, R-12, R-13:** ShellProcessAdapter + IPC protocol v1 + UI integration

### Phase 5 (Windows) — Packaging
- **R-11, R-14, R-19, R-20:** Installer, clean VM tests, signed updates

### Phase 6 (Testing) — Validation
- **R-09, R-18:** Full test matrix execution

### Phase 7 (Release) — Compliance
- **R-02, R-24, R-25:** License audit, SBOM, release automation, documentation

---

## Go/No-Go Decision Points

| Gate | Criteria | If No-Go |
|------|----------|----------|
| **Phase 1 complete** | mongocxx vertical slice + mongosh IPC + Qt6 build + installer prototype all work | Re-evaluate architecture; consider staying on Qt5.15 commercial; investigate alternative shell |
| **Phase 2 complete** | Clean Windows build from scratch; unit tests pass; DPAPI migration works; CI green | Fix build/test infra before proceeding |
| **Phase 3 complete** | MongoDB 4.2 + latest stable pass mandatory compatibility suite (CRUD, auth, TLS, BSON) | Debug driver adapter; may need version-specific workarounds |
| **Phase 4 complete** | Shell E2E tests pass on 4.2 and latest; multi-tab, cancel, history work | Fallback: keep legacy shell for v1 (with security warning) — **not preferred** |
| **Phase 5 complete** | Clean Win10/Win11 install/uninstall/upgrade works; no missing DLLs | Fix packaging |
| **Phase 6 complete** | All mandatory tests pass; no Critical/High defects | Fix defects; delay release |
| **Phase 7** | Maintainer approves Draft Release | Hold |

---

## External Dependencies / Blockers

| Blocker | Description | Workaround |
|---------|-------------|------------|
| GitHub permissions | Cannot create Actions secrets, environments, or Draft Release | Prepare all locally; document exact GH CLI commands for maintainer |
| Code signing cert | No EV/OV certificate for Authenticode | Release unsigned; document SmartScreen warning; maintainer signs post-approval |
| MongoDB Atlas test creds | No Atlas credentials for SRV/TLS testing | Use local replica set + self-signed certs; document Atlas as "Best effort" |
| Windows 10 test VM | Need clean Win10 21H2+ for validation | Use GitHub Actions `windows-2022` (Win10 compat) or local Hyper-V |
| Maintainer review cycles | Async review may stall phases | Time-box reviews; proceed with documented assumptions; flag decisions |

---

## Conclusion

**Highest risks are R-01, R-02, R-03, R-05 — all addressable in Phase 1.**  
The modernization is **technically feasible** based on mongosh IPC probes and mongocxx availability.  
Primary effort is **systematic replacement of legacy driver/shell** with modern equivalents, not invention.

**Recommendation:** Proceed to Phase 1 with focused prototypes for the four critical risks.