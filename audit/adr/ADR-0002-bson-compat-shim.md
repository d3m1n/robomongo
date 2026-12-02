# ADR-0002: Legacy mongo:: BSON Compatibility via Wrapper Shim

- Status: Proposed
- Date: 2026-12-03
- Owners: Autonomous Technical Lead

## Context

The Robo 3T GUI, domain, and shell code (70+ files) was written against the removed
legacy MongoDB C++ driver API (`mongo::BSONObj`, `mongo::BSONElement`, `mongo::BSONObjBuilder`,
`mongo::DBClientBase`, `mongo::logger`, etc.). The modernization (ADR-0001) replaces the
driver with mongocxx/bsoncxx 4.4.0. To preserve the GUI without a rewrite, a compatibility
layer must bridge the legacy API to bsoncxx.

## Options considered

1. **Full rewrite of GUI/domain code to bsoncxx** — cleanest long-term but large, risky, slow.
2. **Compatibility wrapper shim** — map legacy `mongo::` types to bsoncxx, iterate migration.
3. **Hybrid** — shim for the BSON types now; migrate transport (DBClientBase→IMongoAdapter)
   and shell (ScriptEngine→ShellAdapter) layers to the new adapters as they are built.

## Decision

Adopt **Option 3 (Hybrid)**:
- Implement `core/bson_compat/` providing legacy `mongo::` types over bsoncxx.
- `BSONObj` is a **wrapper class** (not a type alias) so it can expose the legacy
  methods (`getStringField`, `getObjectField`, `isEmpty`, `firstElement`, `json`, ...).
- `BSONElement` is a wrapper over `bsoncxx::document::element`.
- Transport and shell layers use the new `IMongoAdapter` / `IShellAdapter` directly.

## Consequences

- The GUI/domain code compiles with minimal edits.
- Legacy API fidelity is required: the shim must faithfully reproduce BSONObj/BSONElement
  method semantics to avoid data/type loss (data-safety is non-negotiable).
- The shim is substantial and must be tested against all BSON types (Int64, Decimal128,
  Binary, Date, Timestamp, Regex, MinKey/MaxKey, ObjectId, DBRef).

## Validation evidence

- `robomongo_adapters.lib` builds clean against vcpkg mongocxx/bsoncxx 4.4.0.
- Phase 1 mongosh IPC bridge passes 60/60 on MongoDB 4.2-9.0.
- The shim is not yet complete; full-GUI compile is the acceptance gate.

## Follow-up actions

- Complete `bson_compat.h`: BSONObj wrapper, BSONElement wrapper, tag types,
  JsonStringFormat/TenGen enums, fromjson/tojson, OID/Timestamp/Date_t.
- Add missing `mongo/` headers (base/status.h, etc.).
- Add BSON fidelity unit tests (all types, no lossy conversion).
- Resolve dbshell PCRE dependency (pcre2) or scope it out.