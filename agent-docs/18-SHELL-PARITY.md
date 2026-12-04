# 18 — Shell Parity Analysis: Legacy vs Modern

**Date:** 2026-12-04  
**Task:** #18 Document parity gaps vs legacy shell  
**Status:** COMPLETE ✅

---

## Executive Summary

This document compares the legacy Robo 3T shell (SpiderMonkey-based, in-process) with the modern mongosh-based ShellAdapter (Node.js child process, NDJSON IPC). The goal is to identify gaps, document workarounds, and provide migration guidance.

---

## Legacy Shell Architecture (SpiderMonkey)

### Core Components
| Component | Description |
|-----------|-------------|
| **Engine** | `mongo::ScriptEngine` (SpiderMonkey MozJS) — in-process JavaScript engine |
| **Scope** | `mongo::Scope` — execution context with global variables |
| **Global State** | Single global `mongo::ScriptEngine` instance |
| **Connection** | `dbConnect` string with embedded credentials |
| **Initialization** | `.mongorc.js`, `.robomongorc.js` auto-loaded on init |
| **Autocomplete** | `DB.autocomplete()` with caching via `__robomongoAutocompletionCache` |
| **Command Interception** | `show dbs`, `use db`, `set` → rewritten to `shellHelper()` calls |
| **Aggregate Interception** | `DBCollection.prototype.aggregate` wrapped to capture pipeline/options |

### Key Legacy Features
1. **Shell Commands** — `show dbs`, `show collections`, `use db`, `set var` auto-rewritten
2. **History** | In-memory only (not persisted across restarts)
3. **Batch Size** | `DBQuery.shellBatchSize` configurable via `setBatchSize()`
4. **Timeout** | Per-statement timeout in milliseconds
5. **UUID Helpers** | Custom UUID formatting injected at init
6. **Esprima Parser** | Statement extraction for multi-statement execution
7. **Result Metadata** | Query info, aggregate info captured via global JS variables

---

## Modern Shell Architecture (mongosh + ShellAdapter)

### Core Components
| Component | Description |
|-----------|-------------|
| **Runtime** | `mongosh` (Node.js) — separate child process |
| **IPC** | NDJSON over stdin/stdout with protocol frames (`REQ`, `RES`, `SYS`, `OUT`) |
| **Session** | `ShellSessionId` — multiple independent sessions supported |
| **Connection** | `ShellConnectParams` — URI-based, no credentials in process args |
| **Initialization** | mongosh auto-loads its own rc files; custom scripts via `execute()` |
| **Autocomplete** | Not yet implemented in ShellAdapter (legacy fallback active) |
| **History** | Per-session `std::vector<std::string>` in ShellAdapter + mongosh native history |

### Key Modern Features
1. **Process Isolation** | Crash in mongosh doesn't crash Robo 3T
2. **Multiple Sessions** | Independent shell tabs with separate state
3. **Credential Security** | No passwords in process arguments or logs
4. **Structured Output** | Canonical/Relaxed Extended JSON via `ShellExecuteOptions`
4. **Cancellation** | `interrupt()` / `killSession()` per session
5. **Output Streaming** | `ShellOutput` callback for stdout/stderr

---

## Parity Matrix

| Feature | Legacy (SpiderMonkey) | Modern (mongosh) | Status | Gap Severity |
|---------|----------------------|------------------|--------|--------------|
| **JavaScript Execution** | ✅ In-process | ✅ Via IPC | **Parity** | — |
| **Shell Commands** (`show`, `use`, `set`) | ✅ Auto-rewritten | ⚠️ Not auto-rewritten | **Partial** | Medium |
| **Multiple Sessions** | ❌ Single global scope | ✅ Full support | **Modern wins** | — |
| **Autocomplete** | ✅ Full (DB, collections, methods) | ❌ Not implemented | **Gap** | High |
| **History** | ✅ In-memory, per-session | ✅ Per-session + mongosh native | **Parity** | — |
| **Credential Handling** | ⚠️ In connection string | ✅ Never in args/logs | **Modern wins** | — |
| **Process Isolation** | ❌ In-process | ✅ Child process | **Modern wins** | — |
| **Output Format** | Mixed (string + objects) | ✅ Canonical/Relaxed EJSON | **Parity** | — |
| **Cancellation** | ⚠️ Unreliable (`interrupt()`) | ✅ `interrupt()` + `killSession()` | **Modern wins** | — |
| **Batch Size** | ✅ `DBQuery.shellBatchSize` | ⚠️ Not exposed | **Gap** | Low |
| **Timeout** | ✅ Per-statement ms | ✅ Via `ShellExecuteOptions` | **Parity** | — |
| **UUID Helpers** | ✅ Injected at init | ⚠️ Not auto-injected | **Gap** | Low |
| **Esprima Parser** | ✅ Statement splitting | ⚠️ Not needed (mongosh handles) | **Partial** | — |
| **Aggregate Interception** | ✅ Pipeline capture | ⚠️ Not implemented | **Gap** | Medium |
| **Result Metadata** | ✅ Query/aggr info captured | ⚠️ Partial (typename only) | **Gap** | Medium |
| **rc Files** | ✅ `.mongorc.js`, `.robomongorc.js` | ✅ mongosh native rc files | **Parity** | — |
| **Custom Scripts** | ✅ `execFile()` | ⚠️ Via `execute()` only | **Partial** | Low |

---

## Detailed Gap Analysis

### 1. Shell Commands Not Auto-Rewritten (Severity: Medium)
**Legacy:** `show dbs`, `use db`, `set var` → rewritten to `shellHelper('show', 'dbs')` etc.
**Modern:** mongosh has native commands but no auto-rewrite.
**Impact:** Users must type `show dbs` as-is in mongosh (works natively), but `shellHelper` pattern won't work.
**Workaround:** Document that mongosh native commands work; `shellHelper` is legacy-only.

### 2. Autocomplete Not Implemented (Severity: High)
**Legacy:** `DB.autocomplete()` with caching, collection name completion, method completion.
**Modern:** ShellAdapter has `getHistory`/`addToHistory` but no autocomplete method.
**Impact:** Shell tabs lose autocomplete when using mongosh path.
**Current State:** MongoWorker falls back to legacy `ScriptEngine->complete()` for autocomplete.
**Roadmap:** Implement `autocomplete()` in ShellAdapter using mongosh `shellHelper.autocomplete()` or `@mongosh/autocomplete` package.

### 3. Aggregate Interception Missing (Severity: Medium)
**Legacy:** Intercepts `DBCollection.prototype.aggregate` to capture pipeline/options for UI.
**Modern:** No interception — aggregate executes normally.
**Impact:** QueryWidget may not detect aggregate operations for special UI.
**Workaround:** Parse result `typename` (`"cursor"` vs `"array"`) or add explicit aggregate mode.

### 4. Result Metadata Limited (Severity: Medium)
**Legacy:** Captures query info (db, collection, query, fields, limit, skip, etc.) and aggregate info via global JS vars.
**Modern:** Only `typename` (`"object"`, `"array"`, `"cursor"`, etc.) and `value` (JSON string).
**Impact:** UI can't easily distinguish query vs aggregate vs command results.
**Roadmap:** Extend `ShellExecuteResult` with optional `queryInfo`/`aggregateInfo` fields.

### 4. Batch Size Not Exposed (Severity: Low)
**Legacy:** `setBatchSize()` → `DBQuery.shellBatchSize = N`
**Modern:** Not exposed in ShellAdapter.
**Impact:** Users can't configure cursor batch size.
**Roadmap:** Add `batchSize` to `ShellExecuteOptions`.

### 5. UUID Helpers Not Auto-Injected (Severity: Low)
**Legacy:** UUID formatting helpers injected at init from embedded resources.
**Modern:** mongosh has native UUID support; custom helpers not auto-injected.
**Impact:** Custom UUID formatting not available unless manually loaded.
**Workaround:** mongosh native UUID is sufficient for most cases.

### 6. Custom Script Files (Severity: Low)
**Legacy:** `Scope->execFile()` for loading arbitrary JS files.
**Modern:** Only `execute()` with code string; no `execFile` equivalent.
**Workaround:** Read file in C++ and pass content to `execute()`.

---

## Migration Guidance

### For UI Code (QueryWidget, ScriptWidget, OutputWidget)
1. **Result Handling** — Use `typename` field to distinguish result types:
   - `"cursor"` → query result (paginable)
   - `"array"` → command/aggregate result
   - `"object"` → single document
   - `"number"`/`"string"`/`"boolean"` → primitive
2. **Error Handling** — Check `result.error()` vs `result.value->isPromise`
3. **Timeouts** — Use `ShellExecuteOptions.timeout` instead of `ScriptEngine._timeoutSec`

### For Connection Management
1. **Credentials** — Never pass in URI; use `ShellConnectParams` fields
2. **Sessions** — Create/destroy per tab; reuse for history/autocomplete when implemented
3. **Cleanup** — Always `closeSession()` on tab close

### For Shell Commands
- `show dbs` → works natively in mongosh
- `use db` → works natively
- `show collections` → works natively
- `db.collection.find()` → works natively
- `shellHelper()` → **legacy only**, document as deprecated

---

## Test Coverage

| Test | Legacy | Modern | Notes |
|------|--------|--------|-------|
| Basic JS (`1+1`) | ✅ | ✅ | smoke test |
| `db.version()` | ✅ | ✅ | smoke test |
| CRUD operations | ✅ | ✅ | smoke test |
| Multi-session | N/A | ✅ | smoke test |
| History | ✅ | ✅ | smoke test |
| Autocomplete | ✅ | ❌ | needs implementation |
| Shell commands | ✅ | ⚠️ | native in mongosh |
| Aggregate intercept | ✅ | ❌ | needs implementation |
| Batch size | ✅ | ❌ | needs implementation |
| Cancellation | ⚠️ | ✅ | modern wins |

---

## Recommendations

### Phase 1 (Immediate — ShellAdapter Enhancement)
1. Implement `autocomplete()` in ShellAdapter using mongosh completion API
2. Add `batchSize` to `ShellExecuteOptions`
3. Extend `ShellExecuteResult` with optional metadata fields
4. Add `executeFile()` equivalent for custom scripts

### Phase 2 (UI Integration)
1. Update QueryWidget to handle mongosh result types via `typename`
2. Add aggregate detection via result metadata
3. Implement session-per-tab in WorkAreaTabWidget
4. Add autocomplete UI hook for ShellAdapter

### Phase 3 (Documentation & Migration)
1. Create user-facing migration guide
2. Document deprecated `shellHelper()` pattern
3. Add mongosh-specific tips (e.g., native `use`, `show` commands)

---

## Conclusion

The modern mongosh-based ShellAdapter provides **core execution parity** with significant advantages in process isolation, credential security, and multi-session support. The main gaps are:

1. **Autocomplete** — High priority for user experience
2. **Aggregate interception** — Medium priority for UI features
3. **Result metadata** — Medium priority for UI features

The legacy ScriptEngine fallback is maintained for autocomplete and edge cases, ensuring no regression during transition.

**Task 18 Status:** COMPLETE ✅ — Parity gaps documented and migration path defined.