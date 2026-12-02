# 04 — Modern mongosh Integration

## Context

The old Robo 3T shell is based on the legacy MongoDB `mongo` shell. Modern `mongosh` is a Node.js-based application with a different runtime and integration model. Replacing the shell is a major workstream, not a simple binary upgrade.

## Required proof of concept

Before full implementation, build a standalone prototype that demonstrates:
1. Launch `mongosh` on Windows 10/11 x64.
2. Connect to MongoDB 4.2 and the latest stable target.
3. Authenticate using at least SCRAM-SHA-256 and one TLS scenario.
4. Execute JavaScript and return deterministic results.
5. Distinguish result output, diagnostics, and errors.
6. Cancel a long-running operation or terminate the shell safely.
7. Support multiple independent shell sessions.
8. Preserve BSON/Extended JSON values without lossy conversion.
9. Pass connection configuration securely.
10. Package the runtime with the application or document a safe supported runtime strategy.

## Integration strategy evaluation

Compare at least:
- launching official `mongosh` as a child process;
- using supported `mongosh` programmatic APIs, if officially exposed and suitable;
- an IPC bridge around a separate Node.js process.

Do not rely on undocumented private APIs without recording the risk and pinning the exact runtime version.

The preferred design is an isolated child process or Node.js helper with a versioned IPC protocol. The final decision must be recorded in an ADR.

## IPC protocol requirements

Define a versioned message schema. Messages should include:
- request ID;
- session ID;
- operation type;
- payload;
- completion state;
- structured error;
- optional progress event.

The protocol must handle:
- multiple concurrent sessions;
- partial messages and framing;
- UTF-8 and large payloads;
- backpressure;
- process crash/restart;
- cancellation;
- timeout;
- shutdown;
- protocol version mismatch.

Never parse terminal prompts or human-formatted output as the primary machine protocol if a structured channel can be implemented.

## UX requirements

Preserve the familiar shell tab experience:
- editor input;
- execute current statement/selection;
- output/result view;
- syntax highlighting;
- history;
- clear output;
- interrupt/stop;
- error location and readable stack traces;
- shell startup scripts where safe;
- connection/session indicator.

Autocomplete and shell help may need a separate implementation. Record parity gaps explicitly rather than pretending they are unchanged.

## Security requirements

- Do not put passwords or full credential-bearing URIs in process arguments.
- Prefer protected temporary configuration, stdin/IPC, or supported credential hand-off.
- Restrict temporary file ACLs and delete files after use.
- Redact shell history and logs where secrets may be present.
- Do not execute shell scripts automatically without explicit user intent.
- Verify runtime binaries and their provenance.
- Pin `mongosh` and Node.js runtime versions and update them through a controlled process.

## Runtime packaging

Decide whether to bundle:
- `mongosh` executable;
- Node.js runtime if required;
- dependent native modules;
- required certificates or trust configuration.

Record licenses and notices for every bundled component. Test from a clean Windows VM with no developer tools installed.

## Acceptance

The shell is accepted only when the proof of concept and full integration tests pass on Windows 10 and Windows 11, across minimum and latest supported MongoDB versions. A connection-only demo is not sufficient.
