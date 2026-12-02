# PAUSE-STATE.md — Robo 3T Modernization Project
**Date:** 2026-12-03  **Branch:** checkpoint/modernization-phase-2

## Current State: Phase 2 — Foundation (In Progress)
The modern dependency stack is fully built via vcpkg. The adapter library compiles clean.
The full legacy GUI executable does NOT yet compile: it needs the `mongo::` BSON
compatibility shim completed (ADR-0002). This is the primary remaining Phase-2 work item.

## What Is Verified Building
- ✅ vcpkg stack: qt5-base 5.15.19, qt5-svg, mongocxx 4.4.0, bsoncxx, OpenSSL 3.6.5,
     libssh2 1.11.1, boost, gtest, fmt, nlohmann-json, qscintilla
- ✅ Modern CMake build (vcpkg toolchain) — configure succeeds
- ✅ robomongo_adapters.lib (DpapiCredentialStore + ShellAdapter)
- ✅ ssh.lib, qscintilla.lib, qjson.lib
- ✅ mongosh IPC bridge (Phase 1) 60/60 on MongoDB 4.2-9.0

## Adapters Implemented
IMongoAdapter, MongoAdapter, IShellAdapter, ShellAdapter, ICredentialStore, DpapiCredentialStore

## Main Remaining Work: Complete `core/bson_compat/`
The legacy `mongo::` BSON API used across 70+ files must be mapped to bsoncxx:
1. `BSONObj` as a wrapper class (not alias) with: getStringField, getObjectField,
   getBoolField, getIntField, getField, hasField, firstElement, isEmpty, nFields,
   json, toString, obj(), iteration, comparisons.
2. `BSONElement` wrapper over bsoncxx::document::element (number, date, Double, Bool,
   String, OID, regex, code, eoo, ok, ...).
3. `mongo::` tag types for BsonUtils templates: Bool, String, NumberInt, NumberDouble,
   NumberLong, Array. Plus `mongo::JsonStringFormat`, `mongo::TenGen`.
4. `mongo::fromjson`/`tojson`, OID, Timestamp, Date_t.
5. Missing headers: `mongo/base/status.h`, `mongo/client/mongo_uri.h` include fix.
6. dbshell needs PCRE (`pcrecpp.h`) — add pcre2 or drop dbshell.

## Next Commands
```
cmake -S . -B D:\dev\robomongo-build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_TOOLCHAIN_FILE=D:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build D:\dev\robomongo-build --config Release --target robomongo_adapters
cmake --build D:\dev\robomongo-build --config Release --target robo3t   # blocked on bson_compat
```

## ADRs
- ADR-0001: Replace legacy MongoDB fork with mongocxx + mongosh (Accepted)
- ADR-0002: Legacy mongo:: BSON Compatibility via Wrapper Shim (Proposed)

## Git
Latest: `checkpoint: modern vcpkg stack builds; adapters library compiles; BSON shim scaffold`

## MongoDB Matrix (Running)
4.2.24, 5.0.33, 6.0.28, 7.0.48, 8.0.38, 9.0.8 on ports 27142-27190.