# ADR-0001: Modernization Direction — Replace Legacy MongoDB Fork with mongocxx + mongosh

**Status:** Proposed  
**Date:** 2026-12-02  
**Owners:** Autonomous Technical Lead  

---

## Context

The `d3m1n/robomongo` fork (Robo 3T v1.4.4) embeds a **forked MongoDB 4.2-era source tree** (`robomongo-shell`) as object files linked directly into the application binary. This provides:

- Legacy MongoDB C++ driver (internal APIs: `DBClientConnection`, `DBClientReplicaSet`, `BSONObj`)
- Legacy shell (MozJS-60 SpiderMonkey) via `mongo::ScriptEngine`
- Custom BSON/JSON conversion using `mongo::fromjson`/`tojson`

**Problems:**
1. **Build dependency:** Requires building MongoDB from source via SCCons, generating platform-specific `.objects` lists — fragile, path-length limited, not reproducible.
2. **SSPL license:** MongoDB server/source is SSPL-1.0; Robo 3T is GPL-3.0 — **legally incompatible for combined distribution**.
3. **No security updates:** Fork stuck at ~4.2 era; cannot backport TLS/auth/wire protocol fixes.
4. **EOL dependencies:** OpenSSL 1.1.1f (EOL Sep 2023), Qt 5.12.8 (EOL Nov 2023), libssh2 1.9.0.
5. **Broken credential encryption:** Custom 64-bit XOR cipher (`SimpleCrypt`) — plaintext-equivalent.
6. **No modern MongoDB support:** Cannot support 5.0, 6.0, 7.0, 8.0+ features (transactions, change streams, sharded transactions, SCRAM-SHA-256 by default, etc.).

---

## Decision

**Replace the entire legacy MongoDB fork with two official, maintained components:**

1. **Database driver:** **mongocxx (official MongoDB C++ driver) + bsoncxx**  
   - Apache-2.0 license (GPL-compatible)  
   - Supports MongoDB 4.2+ (current 3.8+ for server 4.2+)  
   - Modern C++17/20 API, connection pooling, topology, TLS, auth  
   - Available via vcpkg/Conan/source build  

2. **Shell:** **mongosh (official MongoDB shell) as bundled child process + JSON Lines IPC**  
   - Apache-2.0 license  
   - Node.js-based, full BSON/Extended JSON fidelity  
   - Supports all modern auth (SCRAM-SHA-256, X.509, OIDC, AWS IAM) and TLS  
   - Proven feasible via Phase 0 probes (canonical EJSON round-trip for all BSON types)  

**Additional mandated changes:**
- **Qt 5.12.8 → Qt 6.5+ LTS** (security updates, modern C++, Windows 11 support)
- **OpenSSL 1.1.1f → OpenSSL 3.2+ LTS**
- **libssh2 1.9.0 → 1.11.x** (Ed25519, RSA-SHA2)
- **Credential storage:** SimpleCrypt → **Windows DPAPI** (`CryptProtectData`)
- **Build system:** CMake + **vcpkg manifest mode** (reproducible, pinned deps)
- **C++ standard:** 17 → **20** (coroutines, concepts, ranges)
- **Packaging:** NSIS + Portable ZIP via CPack (staged deps: Qt, mongosh, OpenSSL, libssh2)

---

## Consequences

### Positive
- **Legal compliance:** Apache-2.0 + GPL-3.0 compatible; SSPL dependency removed
- **Security:** Maintained dependencies, DPAPI credentials, modern TLS, per-connection config
- **Compatibility:** MongoDB 4.2 through latest stable (8.x at freeze) with capability-based feature gating
- **Maintainability:** Official drivers with semantic versioning, security advisories, community support
- **Build reproducibility:** vcpkg manifest pins exact versions; no SCons/MongoDB fork build
- **Shell modernization:** mongosh provides modern JS, better output, history, autocomplete (future)
- **Architecture:** Clean adapter layer separates UI from driver/shell/runtime

### Negative
- **Significant code replacement:** ~6,500 lines of legacy driver/shell/BSON code removed/replaced
- **Qt 5 → 6 migration:** API breaks (QString, signals/slots, WebEngine, QVariant) — estimated 2-3 weeks
- **mongosh IPC protocol:** Not officially standardized; must maintain adapter against pinned version
- **Shell autocomplete gap:** mongosh has no public completion API — accept gap for v1
- **Bundle size increase:** mongosh (~80MB) + Node.js bundled vs. legacy in-process shell
- **Process-per-shell-tab:** ~60MB RAM per tab vs. shared in-process engine

### Risks Mitigated
| Risk | Mitigation |
|------|------------|
| mongocxx API mismatch | Vertical slice prototype in Phase 1 |
| mongosh IPC instability | Pin mongosh version; bundle; integration tests |
| Qt6 migration scope | Phase 1 hello-world + core widget compile test |
| BSON fidelity loss | Canonical EJSON round-trip tests for ALL types (Phase 3) |
| Credential migration | DPAPI migration on first unlock; backup old format |

---

## Validation Evidence (Phase 0)

1. **mongocxx availability:** Confirmed via vcpkg (`mongocxx`, `bsoncxx` packages exist for Windows x64)
2. **mongosh IPC feasibility:** Probes executed against live MongoDB 4.2 and 8.0 containers:
   - Structured JSON Lines IPC (stdin/stdout) works
   - SCRAM-SHA-256 auth works on both versions
   - Canonical EJSON round-trip preserves: Int64, Decimal128, Date, Timestamp, Binary (subtype 0x00/0x04), Regex, MinKey, MaxKey, ObjectId, DBRef, null, nested objects/arrays
   - Process startup ~200ms, memory ~60MB/tab
   - Cancellation via process termination works
3. **Qt6 + QScintilla2 + WebEngine:** Available via vcpkg for Windows MSVC
4. **DPAPI:** Windows `CryptProtectData`/`CryptUnprotectData` confirmed available on Win10/11
5. **vcpkg manifest mode:** Supported in CMake via toolchain file

---

## Alternatives Considered

| Alternative | Why Rejected |
|-------------|--------------|
| Upgrade MongoDB fork to 5.0/6.0/7.0 | SSPL license unchanged; build complexity extreme; internal API churn; no security team |
| Embed Node.js + mongosh source | V8/Node ABI instability; massive build complexity; security surface; not supported |
| Use `@mongosh/service-provider-core` as library | Private API; not published for embedding; version lock; unsupported |
| Keep legacy shell, only upgrade driver | SSPL license still blocks distribution; shell is attack surface; no modern JS |
| Qt 5.15 commercial LTS | Cost; still EOL 2025; delays inevitable Qt6 migration |
| Qt 5.15 open source (community) | No security guarantees; LGPL static linking obligations; patch maintenance burden |

---

## Follow-up Actions

1. **Phase 1:** Build four parallel prototypes (mongocxx vertical slice, mongosh IPC bridge, Qt6 compile test, NSIS installer prototype)
2. **ADR-0002:** Qt version finalization (after Phase 1 Qt6 prototype)
3. **ADR-0003:** mongosh IPC protocol versioning (after Phase 1 IPC prototype)
4. **ADR-0004:** Credential migration strategy (Phase 2)
5. **ADR-0005:** Capability detection design (Phase 3)

---

## Approval

**Required:** Maintainer review and approval before Phase 1 implementation begins.  
**Gate:** All four Phase 1 prototypes must demonstrate technical feasibility.