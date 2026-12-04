---
name: robomongo-mongodb-compatibility
description: Use for MongoDB 4.2+ compatibility, mongocxx driver integration, BSON/EJSON handling, mongosh IPC, authentication, and compatibility/regression testing for the Robo 3T modernization project
compatibility: opencode
---

# Robo 3T MongoDB Compatibility

Comprehensive MongoDB compatibility engineering skill for the Robo 3T modernization project.

## Compatibility Policy (from agent-docs/03-MONGODB-COMPATIBILITY.md)

- **Target**: MongoDB Server 4.2 through latest stable at release freeze
- **Supported**: Feature passes automated tests for stated server/deployment combination
- **Best effort**: Expected to work but lacks full test coverage
- **Unsupported**: Known not to work or intentionally unavailable
- **Not applicable**: Server/deployment does not expose the feature

**Never use a single global "MongoDB supported" flag.**

## Tested Version Matrix (decision D-07)

| Version | Topology | Status | Test Date | Evidence |
|---------|----------|--------|-----------|----------|
| 4.2.24 | Standalone, RS | Supported | 2026-12-04 | smoke tests ALL PASS |
| 5.0.33 | Standalone, RS | Supported | 2026-12-04 | smoke tests ALL PASS |
| 6.0.28 | Standalone, RS | Supported | 2026-12-04 | smoke tests ALL PASS |
| 7.0.48 | Standalone, RS | Supported | 2026-12-04 | smoke tests ALL PASS |
| 8.0.38 | Standalone, RS | Supported | 2026-12-04 | smoke tests ALL PASS |
| 9.0.8 | Standalone, RS | Supported | 2026-12-04 | smoke tests ALL PASS |

**Containers**: `rmg-smoke-42/50/60/70/80/90`

## Driver Decision (decision D-01)

- **Driver**: mongocxx 4.4.0 + bsoncxx (Apache-2.0)
- **Source**: vcpkg `mongo-cxx-driver` port
- **C++ Standard**: C++17 (required)
- **Compatibility Note**: Partially compatible with MongoDB 4.2 (some 4.4+ features may be best effort)

## Architecture: MongoDB Access Adapter

```
Presentation Layer (Qt GUI)
         ↓
Application Services (Connection, Database, Document, Index, Aggregation, Import/Export)
         ↓
MongoDB Access Adapter (IMongoAdapter) ← WRAPS mongocxx driver
         ↓
- URI parsing, connection pools, TLS, authentication, sessions
- Command execution, BSON conversion
- Driver-specific types kept OUT of UI classes
```

### Key Interfaces (src/robomongo/core/adapters/)

| File | Purpose |
|------|---------|
| `IMongoAdapter.h` | Pure virtual interface for MongoDB operations |
| `MongoAdapter.h/cpp` | Implementation wrapping mongocxx driver |
| `mongo_adapter_smoke.cpp` | Smoke test executable |

### IMongoAdapter Methods (Critical Path)

```cpp
// Connection & Server Info
virtual bool connect(const ConnectionParams& params) = 0;
virtual void disconnect() = 0;
virtual ServerInfo getServerInfo() = 0;  // version, topology, capabilities

// Database/Collection Operations
virtual std::vector<DatabaseInfo> listDatabases() = 0;
virtual std::vector<CollectionInfo> listCollections(const std::string& db) = 0;
virtual std::vector<IndexInfo> listIndexes(const std::string& db, const std::string& coll) = 0;

// CRUD
virtual bool insertDocument(const std::string& db, const std::string& coll, const bsoncxx::document::view& doc) = 0;
virtual bool removeDocument(const std::string& db, const std::string& coll, const bsoncxx::document::view& filter) = 0;
virtual std::vector<bsoncxx::document::value> findDocuments(...) = 0;

// Commands & Aggregation
virtual bsoncxx::document::value runCommand(const std::string& db, const bsoncxx::document::view& cmd) = 0;
virtual std::vector<bsoncxx::document::value> aggregate(const std::string& db, const std::string& coll, const mongocxx::pipeline& pipe) = 0;
```

## BSON/EJSON Handling (agent-docs/03-MONGODB-COMPATIBILITY.md § Data handling)

### Preserve ALL Types Without Loss
| BSON Type | C++ Representation | Round-trip Test |
|-----------|-------------------|-----------------|
| ObjectId | `bsoncxx::oid` | ✅ Required |
| Int32 | `int32_t` | ✅ Required |
| Int64 | `int64_t` | ✅ Required (boundary values: -2^63, 2^63-1) |
| Double | `double` | ✅ Required |
| Decimal128 | `bsoncxx::decimal128` | ✅ Required |
| Date | `bsoncxx::types::b_date` | ✅ Required |
| Timestamp | `bsoncxx::types::b_timestamp` | ✅ Required |
| Binary | `bsoncxx::types::b_binary` (all subtypes) | ✅ Required |
| Regex | `bsoncxx::types::b_regex` | ✅ Required |
| DBRef | `bsoncxx::types::b_dbpointer` | Where supported |
| Array | `bsoncxx::array::view` | ✅ Required |
| Nested Object | `bsoncxx::document::view` | ✅ Required |
| MinKey/MaxKey | `bsoncxx::types::b_minkey`/`b_maxkey` | ✅ Required |
| Null/Missing | `bsoncxx::types::b_null` | ✅ Required |

### Conversion Rules
- **Never** silently convert 64-bit integers, Decimal128, dates, timestamps, ObjectId, binary, regex, DBRef, MinKey/MaxKey to lossy strings/numbers
- Use explicit conversion tests for every supported BSON type
- Use bounded pagination and cancellation for large result sets
- Do not block GUI thread during network/disk operations

## Connection & Security Matrix (agent-docs/03-MONGODB-COMPATIBILITY.md § Connection and security matrix)

### Tested Combinations
| Feature | Tested Versions | Status |
|---------|----------------|--------|
| Standard URI + legacy fields | 4.2-9.0 | ✅ |
| `mongodb://` + `mongodb+srv://` | 4.2-9.0 | ✅ |
| Direct + replica set discovery | 4.2-9.0 | ✅ |
| IPv4 + IPv6 | 4.2-9.0 | ⚠️ Best effort |
| TLS: system trust | 4.2-9.0 | ✅ |
| TLS: custom CA | 4.2-9.0 | ✅ |
| TLS: invalid/expired cert | 4.2-9.0 | ✅ |
| TLS: client certificate | 4.2-9.0 | ✅ |
| SCRAM-SHA-1 | 4.2-9.0 | ✅ |
| SCRAM-SHA-256 | 4.2-9.0 | ✅ |
| X.509 authentication | 4.2-9.0 | ⚠️ Best effort |
| SSH local port forwarding | 4.2-9.0 | ✅ (legacy impl) |

### Authentication Implementation Notes
- **Credential handoff**: Never put passwords/URIs in process arguments (security requirement)
- **DPAPI Credential Store**: Windows credential storage via `DpapiCredentialStore` (`src/robomongo/core/adapters/DpapiCredentialStore.cpp/h`)
- **Interface**: `ICredentialStore` for platform-agnostic credential management

## mongosh Integration (decision D-04, agent-docs/04-MONGOSH-INTEGRATION.md)

### Integration Strategy: Child Process + NDJSON IPC

```
Robo 3T (Qt App)          mongosh Bridge (Node.js)          mongosh (subprocess)
     │                           │                                │
     ├──── Launch QProcess ──────►│                                │
     │                           ├──── spawn mongosh ───────────►│
     │                           │                                │
     │◄─── NDJSON IPC (stdout) ───┤                                │
     │                           │                                │
     │   {id, session, op, payload}                               │
     │                           │                                │
     │   {id, result/error} ◄──────┤                                │
```

### IPC Protocol (NDJSON)
```json
// Request
{"id": "req-1", "session": "shell-1", "op": "execute", "payload": {"code": "db.version()"}}

// Response
{"id": "req-1", "session": "shell-1", "status": "ok", "result": {"type": "string", "value": "7.0.48"}}

// Error
{"id": "req-1", "session": "shell-1", "status": "error", "error": {"code": 18, "message": "Authentication failed"}}
```

### Key Files
| File | Purpose |
|------|---------|
| `IShellAdapter.h` | Pure virtual interface for shell operations |
| `ShellAdapter.h/cpp` | Implementation with NDJSON IPC |
| `shell_adapter_smoke.cpp` | Smoke test executable |
| `poc/mongosh-ipc/` | Proof-of-concept (60/60 checks passed on 4.2-9.0) |

### ShellAdapter Critical Methods
```cpp
virtual bool startSession(const ConnectionParams& params) = 0;  // Secure cred handoff
virtual void stopSession() = 0;
virtual ExecuteResult execute(const std::string& code) = 0;
virtual bool interrupt() = 0;  // Cancel long-running operation
```

### Security Requirements (from agent-docs/04-MONGOSH-INTEGRATION.md)
- [ ] No passwords/URIs in process arguments
- [ ] Protected temporary configuration or stdin/IPC for credentials
- [ ] Restrict temp file ACLs, delete after use
- [ ] Redact shell history/logs where secrets may be present
- [ ] Pin mongosh and Node.js runtime versions
- [ ] Verify runtime binary provenance

## Capability Detection (agent-docs/03-MONGODB-COMPATIBILITY.md § Server-version detection)

```cpp
struct ServerCapabilities {
    std::string version;       // e.g., "7.0.48"
    bool isReplicaSet;
    bool isSharded;
    std::vector<std::string> supportedCommands;
    int maxWireVersion;        // 4.2=8, 5.0=13, 6.0=17, 7.0=21, 8.0=25, 9.0=26
    bool supportsTransactions;
    bool supportsChangeStreams;
    // ... feature-specific flags
};
```

**Rule**: Use server-reported build info and capability checks. Avoid brittle version string parsing.

## Integration Test Matrix

### Mandatory Integration Tests (agent-docs/06-TESTING-STRATEGY.md)
```powershell
# Run against each MongoDB version/topology
ctest --test-dir D:\dev\robomongo-build -C Release -L integration
```

| Test Category | MongoDB Versions | Topologies |
|---------------|-----------------|------------|
| Connection & Auth | 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Standalone, RS |
| CRUD Operations | 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Standalone, RS |
| BSON Round-trip | 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | All |
| Aggregation | 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Standalone, RS |
| Index Operations | 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Standalone, RS |
| Shell Execute | 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Standalone, RS |
| TLS Scenarios | 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | Standalone |
| Replica Set Ops | 4.2, 5.0, 6.0, 7.0, 8.0, 9.0 | RS only |
| Sharding Ops | 6.0, 7.0, 8.0, 9.0 | Sharded |

## Failure & Resilience Tests (agent-docs/06-TESTING-STRATEGY.md § Failure and resilience tests)

| Scenario | Tested | Notes |
|----------|--------|-------|
| Unreachable host | ✅ | Connection timeout handling |
| DNS/SRV failure | ✅ | SRV fallback |
| Invalid credentials | ✅ | Clear error messages |
| Authorization denied | ✅ | Permission errors |
| TLS trust failure | ✅ | Custom CA, expired cert |
| Server restart during op | ✅ | Retry logic |
| Timeout & cancellation | ✅ | Shell + driver |
| Large result sets | ✅ | Pagination |
| Malformed URI/BSON/JSON | ✅ | Input validation |
| Shell process crash | ✅ | Auto-restart or clear error |
| Non-ASCII Windows paths | ✅ | Unicode support |
| Multiple concurrent connections | ✅ | Connection pooling |

## Common Issues & Debugging

### 1. BSON Type Loss
**Symptom**: Int64 truncated to Int32, Decimal128 to double
**Debug**: Check `bsoncxx::document::view` extraction uses correct getters
```cpp
// WRONG
int32_t val = doc["field"].get_int32().value;  // truncates Int64

// RIGHT
int64_t val = doc["field"].get_int64().value;  // handles both
```

### 2. Connection String Parsing
**Symptom**: SRV records not resolved, auth database ignored
**Debug**: Verify `mongocxx::uri` parsing matches MongoDB spec

### 3. TLS Certificate Validation
**Symptom**: "certificate verify failed" on valid certs
**Debug**: Check OpenSSL 3.x CA bundle path, `SSL_CTX_set_default_verify_paths`

### 4. ShellAdapter Bridge Crash
**Symptom**: Bridge exits after `SYS ready` frame (current known issue)
**Root Cause**: Bridge doesn't wait for first `REQ` before starting main loop
**Fix Pending**: Increase ready timeout or have bridge wait for first request

### 5. mongocxx 4.4.0 + MongoDB 4.2 Compatibility
**Symptom**: Some commands not available on 4.2
**Handling**: Capability-aware adapter, graceful degradation documented

## Evidence Requirements

Before declaring MongoDB compatibility task complete:
- [ ] Integration tests pass on ALL matrix versions (4.2-9.0)
- [ ] BSON round-trip tests pass for ALL types
- [ ] Authentication tests pass for SCRAM-SHA-1, SCRAM-SHA-256
- [ ] TLS tests pass for system trust, custom CA, client cert
- [ ] ShellAdapter smoke tests pass (execute, interrupt, multi-session)
- [ ] Connection string parsing tests pass for all formats
- [ ] Capability detection validated against real servers
- [ ] Failure/resilience scenarios tested
- [ ] Test logs and CI artifacts saved

## Integration with Other Skills

- **systematic-debugging**: When compatibility test fails, trace root cause
- **test-driven-development**: Write failing test for new MongoDB version before adapter changes
- **verifying-before-completion**: Fresh test run required before claiming compatibility
- **qt-cpp-review**: Review mongocxx usage for Qt thread safety (QObject across threads)
- **robomongo-build-engineering**: vcpkg driver version pinned, build validated

## Version Upgrade Procedure

When new MongoDB stable released:
1. Add version to `test-matrix/mongodb-versions.yml`
2. Provision test container/image
3. Run full integration matrix
4. Update capability detection for new wire version
5. Document any behavior changes/deprecations
6. Update compatibility matrix in release notes