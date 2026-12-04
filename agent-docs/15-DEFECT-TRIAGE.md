# 15 — Defect Triage (Release Candidate)

**Task:** supports #26 (Triage all defects), prepared 2026-12-04.
**Method:** consolidation of every known defect/limitation/deferred finding from
code reviews (Task 17 review), execution logs, the parallel logging/diagnostics
audit (`LOGGING-AND-DIAGNOSTICS-AUDIT.md`), and release notes. Exploratory
testing (#25) may add new entries — append, do not renumber.

Severity: **C**ritical (blocks release) / **H**igh (fix before release or
explicitly document as a limitation with justification) / **M**edium /
**L**ow. Disposition: `fix-now`, `fix-before-release`, `document` (limitation),
`defer` (post-release), `needs-info`.

---

## Open defects

| ID | Sev | Area | Description | Disposition |
|----|-----|------|-------------|-------------|
| D-1 | H | Packaging | NSIS installer has no build evidence (makensis absent locally; CI job unvalidated). Portable ZIP is complete and verified. | fix-before-release (CI run) |
| D-2 | H | Validation | Clean Windows 10/11 x64 machine pass not performed (task 21). Local clean-environment launch (package-only PATH, empty APPDATA, window handle) is the only pre-validation. | fix-before-release (external VM) |
| D-3 | H | Compatibility | `mongodb+srv://` URIs not resolved (UriParser gap). Fallback: standard `mongodb://` seeds work. | document (limitation in release notes) |
| D-4 | H | Migration | Saved passwords from legacy versions require one-time re-entry (DPAPI replaces SimpleCrypt; `migrateFromLegacy()` returns manual re-entry). Connections/config themselves load (0.8.5+). | document (accepted, in release notes) |
| D-5 | H | UX parity | Autocomplete still uses the legacy engine (ShellAdapter does not provide completion). | document for RC; defer modern completion post-release |
| D-6 | M | UX parity | Welcome Tab Chromium content unavailable: Qt WebEngine is absent from the vcpkg qt5-base stack (install rules guard its absence; legacy SDK feature). See install guard in `RobomongoInstall.cmake`. | document / defer (needs qt-webengine port or feature removal decision) |
| D-7 | M | Diagnostics | No file log appender in the GUI app: `qInstallMessageHandler` absent, Windows GUI subsystem has no console, so startup diagnostics before the log panel exists are lost (motivated the parallel LogSink work). | fix-now (logging session, in flight — LogSink) |
| D-8 | M | Diagnostics | Log panel is hidden by default and truncates messages at 500 chars; in-memory only (no export). Original behavior — parity, but limits triage of field issues. | defer (post-release improvement candidate) |
| D-9 | M | Shell | `interrupt()` latency: kill (3 s) + bridge restart (up to 5 s start + 30 s ready) per session; `StopScriptRequest` loops sessions sequentially. Spec-mandated (session must stay usable). Worst case ~35 s+/session on the worker thread. | document / optional tightening (tighter restart ready-wait or lazy restart) |
| D-10 | M | Shell | Bridge restart resets mongosh-side context (current db, user globals); `session.currentDatabase` may go stale relative to the fresh bridge (defaults to URI db). Scripts using `db.getSiblingDB(...)` explicitly are unaffected. | document; optional fix: reset `session.currentDatabase` to auth db after restart |
| D-11 | L | Shell | Narrow race: `killSession`/`closeSession` concurrent with `interrupt()` may start a bridge for an already-removed session; orphan is killed on destruction (no permanent leak). | accept (documented) |
| D-12 | L | Shell | `sp->ready` / `session.connected` written without `proc.mutex` (benign bool writes; no torn reads on x64). | accept |
| D-13 | L | CI | `mongodb-smoke` job not yet executed on GitHub: Linux mongo containers on Windows runner + npm-mongosh layout unverified. | fix-before-release (first CI run) |
| D-14 | L | CI | SBOM/packaging/deploy jobs unvalidated on GitHub for the same reason. | fix-before-release (first CI run) |
| D-15 | L | Docs | Wait-for-release docs: release notes mark all pending gates (by design of the draft). | resolve with tasks 21/24/25 |

## Resolved in this branch (reference — not open)

- GUI startup access violation (service_context shim UB) — fixed `8514a9ce`.
- Package DLL closure gaps (double-conversion/pcre2-16) — fixed `8514a9ce`, gate `verify-install-closure.ps1`.
- CPack config unparseable (never-worked packaging) — fixed `25c04304`.
- `execute()` crash on undefined completion values; fail-fast on process death; real `interrupt()` preserving sessions; credential-free logging — Task 17, `0b98b4cf`.
- Branding centralization; artifact naming; stale copyright year — Task 22, `e8aa8f7d`.

## Triage instructions for the human pass (#25)

1. Execute `agent-docs/16-MANUAL-TEST-PLAN.md` scenarios; append new defects
   as D-16+ with reproduction steps.
2. Confirm/deny the `document` dispositions above (each becomes a release-note
   limitation or a fix ticket).
3. D-1/D-2 are the release gates; all others may ship as documented limitations
   for the RC.

## Resolved during live-testing session (2026-12-05, commit b1a522f8 / 2cee607c)

- **D-16 (High, RESOLVED)**: BSONObj::getField threw bsoncxx
  'cannot return the type of uninitialized element: view is invalid: unset document::element'
  for missing fields - broke SSH connection establish and masked server errors on ok:0
  replies. Legacy contract restored (missing field = eoo element); 3 unit tests.
- **D-17 (High, RESOLVED)**: mongocxx::instance was a per-adapter member - the second
  connection failed with 'cannot create a mongocxx::instance object if one has already been
  created'; adapter destruction killed the driver under others. One process-lifetime
  instance (magic static, foreign-owner tolerant); 2 unit tests.
- **D-18 (Medium, RESOLVED)**: 'Failed to execute listdatabases command' carried no reason
  (getDatabaseNamesSafe swallowed the exception); reason now propagated to both error
  replies. getUsers 'Failed to get error message.' fallback now includes the reply JSON.
