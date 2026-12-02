# 02 — Target Architecture

## Architecture objective

Preserve the existing Qt desktop experience while separating UI behavior from database protocol, shell runtime, and operating-system integration.

The exact target technology versions must be selected after the audit and a proof-of-concept. Do not blindly upgrade Qt or replace every dependency in one change.

## Proposed logical components

1. **Presentation layer**
   - Existing Qt windows, dialogs, editors, tree views, result tabs.
   - No direct MongoDB wire-protocol or shell-runtime dependencies.
2. **Application services**
   - Connection service, database explorer service, document service, index service, aggregation service, import/export service.
   - Own validation, orchestration, cancellation, and user-facing errors.
3. **MongoDB access adapter**
   - Wrap a currently maintained official MongoDB driver.
   - Own URI parsing, connection pools, TLS, authentication, sessions, command execution, BSON conversion.
   - Keep driver-specific types out of UI classes.
4. **Shell adapter**
   - Own lifecycle and communication with `mongosh`.
   - Expose a stable application-level interface to shell tabs.
   - Must not make GUI code depend on Node.js internals.
5. **Platform services**
   - Credential storage, filesystem, process management, SSH tunnel, logging, crash reporting.
6. **Compatibility and capability layer**
   - Detect server version and topology.
   - Feature-gate operations based on actual server capabilities, not only version strings.
7. **Packaging/runtime**
   - Install application and required runtimes in a predictable, isolated layout.

## Driver decision

Evaluate the official MongoDB C++ driver and/or another official supported driver suitable for the existing C++/Qt application. Document:
- supported server versions;
- supported C++ standard and toolchain;
- TLS and authentication capabilities;
- connection string/SRV support;
- BSON compatibility;
- Windows binary distribution;
- licensing and security maintenance;
- ABI and packaging risks.

Do not use an obsolete driver merely because it is already in the repository. Do not choose a driver until a small vertical-slice prototype passes connection, CRUD, TLS, authentication, and BSON round-trip tests against the target server matrix.

## Shell decision

Treat `mongosh` as an independently versioned runtime with a defined IPC boundary. Prefer a child process with a structured communication protocol over attempting to link Node.js into the legacy Qt process unless the audit proves in-process embedding is stable, supported, and maintainable.

The adapter must address:
- process startup and shutdown;
- profile/connection hand-off without exposing secrets in command-line arguments or logs;
- structured input/output;
- stdout/stderr separation;
- asynchronous operations;
- cancellation and timeout;
- shell history;
- startup scripts;
- result rendering;
- shell-to-GUI helper APIs;
- error mapping;
- compatibility with supported `mongosh` versions.

A plain interactive terminal pipe is not sufficient if it cannot reliably delimit results and distinguish prompts, errors, and asynchronous output. Prototype a structured protocol before committing to an implementation.

## Brand-neutral configuration

Centralize:
- product display name;
- executable name;
- application/user-data ID;
- installer publisher and product name;
- icons and artwork;
- website/support URLs;
- release repository and update metadata.

Keep compatibility with existing Robo 3T user data. Do not change the existing settings directory until a migration and rollback strategy exists.

## Data handling

- Preserve BSON types and Extended JSON semantics.
- Never silently convert 64-bit integers, Decimal128, dates, timestamps, ObjectId, binary, regex, DBRef, or MinKey/MaxKey into lossy strings/numbers.
- Use explicit conversion tests for every supported BSON type.
- Use bounded pagination and cancellation for large result sets.
- Do not block the GUI thread during network or disk operations.
- Ensure all background tasks have deterministic cleanup.

## Error handling and observability

- Use structured internal error categories: connection, authentication, TLS, authorization, server command, serialization, shell, timeout, cancellation, local IO.
- Present actionable but non-sensitive UI messages.
- Redact credentials, tokens, private keys, and connection-string secrets.
- Add diagnostic logs with configurable verbosity and a safe export path.

## Architecture decision records

Any major choice must be recorded under `agent-docs/adr/` with context, options, decision, consequences, rejected alternatives, and validation evidence.
