# LOGGING-AND-DIAGNOSTICS-AUDIT — Original Robo 3T vs Modernization Branch

**Date:** 2026-12-05
**Scope:** diagnostic/logging infrastructure of the original Robo 3T implementation present
in this repository (`src/robomongo`), traced against actual source code, and its state on
the modernization branch. Read-only audit — no application source modified.
**Motivation:** the modernized GUI currently crashes at startup (PAUSE-STATE.md / task #38)
and an AI agent has no way to obtain runtime diagnostics from the app; this audit maps what
exists before proposing the smallest extension.

---

## 1. Actual source files and classes

| Component | Files | Notes |
|---|---|---|
| Logger (core) | `src/robomongo/core/utils/Logger.h/.cpp` | `Logger` = QObject + `LazySingleton`; `print()` (3 overloads) emits signal `printed(QString, mongo::logger::LogSeverity)`; `LOG_MSG()` macro-style helper (main thread); `sendLog()` sends `LogEvent` over EventBus (worker threads); `debugLog()` = `std::cout` gated by settings `debugMode` |
| LogEvent | `src/robomongo/core/events/MongoEvents.h:1248-1297` | `LogLevel` enum `RBM_ERROR=1, RBM_WARN=2, RBM_INFO=3, RBM_DEBUG=100`; `informUser` flag; bridges to legacy `mongo::logger::LogSeverity` |
| Log routing (core) | `src/robomongo/core/domain/App.cpp:264-275` (`App::handle(LogEvent*)`) | `LOG_MSG(...)` → Logger signal → panel; if `informUser` → **modal QMessageBox** |
| Log panel (UI) | `src/robomongo/gui/widgets/LogWidget.h/.cpp` | `QTextEdit` (read-only), timestamped + color-coded entries, **truncates messages at 500 chars**, context menu "Clear All"; in-memory only |
| Panel wiring | `src/robomongo/gui/MainWindow.cpp:1278-1294` | Dock "Logs", **hidden by default**, toggle via **View→Logs / Ctrl+L** (`toggleLogs`); connected to `Logger::printed` at construction time |
| SSH log core | `src/robomongo/ssh/log.c`, `ssh.h:9-12,50-51`, `private.h:85` | `ssh_log_v()`: ERROR/WARN → `session->lasterror` + `fprintf(stderr)` + optional `logcallback`; INFO/DEBUG gated by `config->loglevel` → `printf` + `logcallback` |
| SSH log wiring | `src/robomongo/core/mongodb/SshTunnelWorker.cpp:52-54,172-174` | `logcallback = &SshTunnelWorker::logCallbackHandler` → `log()` → `LogEvent` → panel; `loglevel` from `SshSettings::logLevel()`; reset to ERROR at teardown (222) |
| Shift diagnostics | `src/robomongo/gui/MainWindow.cpp:865-877` | **Shift + Connect**: `sshSettings()->setLogLevel(100)` (debug) + `toggleLogs(true)` (opens panel) |
| Shift + Enter (dialog) | `src/robomongo/gui/dialogs/ConnectionsDialog.cpp:445-448` | Shift+Return accepts the connections dialog → same MainWindow Shift path |
| Connection Test diagnostics | `src/robomongo/gui/dialogs/ConnectionDiagnosticDialog.cpp` (+ `ConnectionDialog.cpp:171 testConnection`) | Staged SSH→connection→auth→list checks, `ConnectionTest` connection type; **"Show error details"** (line 56) → QMessageBox with full `_lastErrorMessage` |
| SSH error surfacing | `SshTunnelWorker.cpp:56-88`, `ssh/log.c:48-60` | `lasterror` → `EstablishSshConnectionResponse` EventError → dialogs/panel |
| Settings store | `src/robomongo/core/settings/SettingsManager.h/.cpp` (63-99, 239, 403, 685) | JSON file `~/.3T/robomongo/<ver>/robomongo.json` (legacy paths migrated); **`debugMode` persisted key** (default false); `SshSettings::logLevel` |
| Credential-log replay | `src/robomongo/app/main.cpp:107-108`, `utils/RoboCrypt.h/.cpp` | RoboCrypt buffers its logs; replayed into panel **after** MainWindow exists |
| Shell binary (separate target) | `src/robomongo/shell/shell/dbshell.cpp:612` | Uses legacy `mongo::logger::globalLogManager()` — N/A for the GUI app |
| Legacy driver logging | not wired in GUI | `mongo::logger` used only for severity types; no `useLogManager`/event-logger attach in GUI code |
| Qt plugin diagnostics | `docs/Debug.md:178-184` | `QT_DEBUG_PLUGINS=1 ./robomongo` — maintainer doc; on Windows GUI subsystem output has no console (see gaps) |

**Deliberately absent in the original:** `qInstallMessageHandler` (0 hits), `QT_DEBUG_PLUGINS`
code (0 hits), command-line parsing (`app/main.cpp:26-113` — argv goes only to Qt and
`mongo::runGlobalInitializersOrDie`; no app flags), `QSettings` (custom JSON store instead),
any file appender for logs (see §2).

## 2. Traced execution paths

### 2.1 Application startup
1. `main()`: `rbm_ssh_init()` → legacy mongo global initializers (TransportLayerASIO setup,
   `uassertStatusOK` — a failure here **exits without any user-visible diagnostic**) →
   `QApplication` → EULA dialog → style init → `MainWindow` (creates log dock, hidden) →
   RoboCrypt log replay → `app.exec()`.
2. Messages emitted before `MainWindow` construction are lost (panel slot not connected yet);
   only RoboCrypt deliberately buffers and replays.
3. No startup log, no version/config dump, no file/console output.

### 2.2 Failed MongoDB connection
- **Primary connect (View→Connect, MainWindow.cpp:879-884):** wrapped in
  `try { _app->openServer(...) } catch (const std::exception &)` →
  **generic** `QMessageBox "Cannot connect to MongoDB (host:port)"`.
  **The actual exception text (`ex.what()`) is discarded** — gap.
- `App::fireConnectionFailedEvent()` publishes `ConnectionFailedEvent` with the error text;
  consumers show it in explorer tree/dialogs; `ConnectionDiagnosticDialog` captures the full
  `_lastErrorMessage` and shows it under "Show error details".
- Connection failures also produce `sendLog(RBM_ERROR)`/`LOG_MSG` entries in the panel when
  they pass through `MongoWorker`/`App` handlers (e.g. App.cpp:286 logs "SSH tunnel closed."
  at **Error** severity).

### 2.3 Failed database operation
- `MongoWorker` routes failures via `sendLog(..., RBM_ERROR, ...)` (5+ sites: lines 110,
  133, 145, 236, 243) → EventBus → `App::handle(LogEvent)` → panel (+ MessageBox if
  `informUser`).
- Script execution errors surface in the shell result tab (`ExecuteScriptResponse` error)
  and via `sendLog` (MongoWorker.cpp:869/891 for adapter failures; 917 logs fallback to
  legacy engine).

### 2.4 SSH connection diagnostics (Shift + Connect)
- Default `logLevel = 1` (ERROR) set at MainWindow.cpp:868; **Shift held during connect**
  (MainWindow.cpp:869-877) sets `logLevel = 100` and opens the panel.
- All `ssh_log_msg/warn/debug` calls then flow: `log.c` level gate → `logcallback`
  (SshTunnelWorker) → `LogEvent` → panel. ERROR/WARN additionally set `session->lasterror`
  which reaches error dialogs/responses regardless of level.
- Every SSH message is ALSO written to `printf/stderr` (log.c:56,69) — **lost** in the
  Windows GUI subsystem build (no console).

### 2.5 Shell execution failure
- Legacy ScriptEngine: exception → `ExecuteScriptResponse` error → result tab + `sendLog`.
- **Modern path (ShellAdapter, current branch):** `createSession`/`execute` failures →
  `Result::error` → `sendLog(RBM_ERROR, "ShellAdapter ... failed: " + error)` (MongoWorker)
  with automatic fallback to legacy engine (logged RBM_INFO at MongoWorker.cpp:917).
- ShellAdapter's own diagnostics (mongosh stderr capture, process error/finished, bridge
  startup failure, waitForResponse timeouts — 8 `qDebug` sites) go to the default Qt
  handler → **discarded** by the GUI-subsystem build.
- `OUT` frames (mongosh `print()` output) are dropped in the GUI integration:
  `IShellAdapter::setOutputCallback` is wired **only** in the smoke test
  (`shell_adapter_smoke.cpp:73`), never in `MongoWorker`.

### 2.6 Qt warning/critical messages
- No `qInstallMessageHandler`. Default handler on Windows GUI subsystem discards output.
- Existing producers: `SimpleCrypt` (3 `qWarning`), `ShellAdapter` (8 `qDebug`) — all lost.

### 2.7 Uncaught exceptions / crashes
- No `std::set_terminate`, no crash handler, no minidump code. Startup aborts
  (`uassertStatusOK` in main) die silently; runtime crashes only appear via Windows Error
  Reporting (Event Log / WER dumps — used during task #38 investigation).

## 3. Modernization branch comparison

| Original component | State on branch |
|---|---|
| Logger / LOG_MSG / sendLog / debugLog | **Intact** (Logger.cpp touched only by a modernization fix) |
| LogWidget + Ctrl+L dock | **Intact** |
| App::handle(LogEvent) routing + informUser MessageBox | **Intact** |
| ConnectionDiagnosticDialog + Show error details | **Intact** |
| Shift+Connect / Shift+Enter SSH diagnostics | **Intact** |
| SettingsManager `debugMode` / robomongo.json | **Intact** (new DpapiCredentialStore integrated alongside) |
| MongoWorker error routing | **Extended**: adapter failures → `sendLog` (869/891/917, 1039-1041) + legacy fallback |
| New: ShellAdapter/MongoAdapter errors | Reach the panel only via MongoWorker `sendLog`; adapter-internal `qDebug` and OUT frames are **lost** (see gaps) |
| New: file logging / console / CLI | **Not added** on the branch |

Reusable without architectural changes: Logger singleton, LogEvent routing, LogWidget,
ConnectionDiagnosticDialog, SshTunnelWorker callback plumbing. The modern adapters already
convert every failure into a `Result::error` string that MongoWorker forwards — the error
*content* is good; what is missing is persistence and visibility of low-level diagnostics.

## 4. Diagnostic coverage matrix

| Component | Existing logging | Persistent log | Console output | Missing |
|---|---|---|---|---|
| Application | startup only via RoboCrypt replay; no version/config dump | **none** | **none** (GUI subsystem) | startup banner, config path dump, exit reason |
| UI | Log panel (Ctrl+L), ConnectionDiagnosticDialog + error details, `informUser` MessageBox | **none** (QTextEdit in-memory, 500-char truncation) | none | panel not persisted; messages before MainWindow lost |
| MongoDB adapter (legacy client) | `sendLog`/`LOG_MSG` error paths in MongoWorker/App/BsonUtils/QueryWidget | none | none | verbose driver logging not attached |
| MongoDB adapter (modern MongoAdapter) | `Result::error` → MongoWorker `sendLog` | none | none | no adapter-level debug trace (topology/URI) |
| Authentication | errors via connection failure events + panel; DPAPI credential errors buffered→panel | none | none | auth failure detail for modern path only as error string |
| Shell / mongosh | execute errors → result tab + `sendLog`; OUT frames **dropped** (callback not wired) | none | **adapter `qDebug` lost** | OUT frames, mongosh stderr to panel, bridge lifecycle to panel |
| SSH | staged Test dialog; `lasterror` dialogs; Shift+Connect → level 100 → `logcallback` → panel | none | `printf/stderr` in log.c (lost) | verbose logs lost without panel open; nothing persisted |
| Qt runtime | **none** (no `qInstallMessageHandler`) | none | none (`QT_DEBUG_PLUGINS` documented but unusable without console) | route Qt messages; plugins diagnostics |
| Exceptions / crashes | generic `catch` in MainWindow:881 (text lost); startup `uassertStatusOK` silent-exits | none | none | crash handler/dump, exception text in dialogs |

## 5. Gap analysis

1. **No persistence anywhere** — the only file reference is `Logger`'s constructor deleting
   `%TEMP%/robomongo.log` when >5 MB (Logger.cpp:16-24); **nothing ever writes it** (dead
   code from an abandoned file-log feature).
2. **No console output** — GUI subsystem; all `printf/stderr/std::cout` (SSH log.c,
   `debugLog`, adapter `qDebug`) is invisible on Windows.
3. **Qt messages unrouted** — the modernization's richest diagnostics (ShellAdapter
   process/bridge/timeout logs) currently vanish.
4. **ShellAdapter OUT frames dropped** in GUI integration (`setOutputCallback` unwired).
5. **Exception text discarded** at MainWindow.cpp:881-884 (generic message only).
6. **No crash/startup-failure diagnostics** — exactly what blocked task #38 (0xC0000005
   diagnosed only via Windows Event Log offsets).
7. Panel limitations: hidden by default, in-memory (lost on exit/blank on late open),
   500-char truncation hides long driver/mongosh error stacks.

## 6. Minimal implementation plan (smallest extension, no new framework)

Ordered; each item is independently shippable and reversible. Reuses Logger/LogEvent/LogWidget —
no duplication.

**P0 — single choke point (≈15 lines, `Logger.cpp` only).**
In `Logger::print(QString, level, notify)` (the only funnel for panel messages):
append `"<time> <level>: <message>\n"` to `%TEMP%/robomongo.log` (open once, keep handle;
rotate at 5 MB — the constructor already anticipates this file). Immediately gives every
existing producer (LOG_MSG, sendLog, SSH callback) a persistent trace.

**P0 — Qt message routing (≈10 lines, `app/main.cpp` only).**
Install a `qInstallMessageHandler` that forwards `qDebug/qWarning/qCritical` into
`Logger::print` (map QtDebug→Log, QtWarning→Warning, QtCritical→Error) **and** to
`OutputDebugStringA`. Zero changes at the 8 ShellAdapter `qDebug` sites — their diagnostics
become visible in the panel and (via DbgView/attached debugger) live during crash
investigation. Initialize Logger *before* `MainWindow` construction and buffer early
messages until the panel slot connects (replays like RoboCrypt already does).

**P1 — ShellAdapter OUT frames (≈5 lines, `MongoWorker.cpp`).**
After `_shellAdapter.reset(...)` in `init()`: `_shellAdapter->setOutputCallback(...)` →
`sendLog(RBM_INFO, out.stdoutText)` (or attach to the script result as legacy engine does).
Restores `print()` output parity with the legacy path.

**P1 — keep the exception text (1 line, `MainWindow.cpp:884`).**
Replace the generic message with `"Cannot connect to MongoDB (%1):\n%2"` + `ex.what()`.

**P2 — optional console attach (≈10 lines, `main.cpp`).**
`AttachConsole(ATTACH_PARENT_PROCESS)` + freopen stdin/out/err when launched from a console
— makes `QT_DEBUG_PLUGINS=1` (docs/Debug.md) and all stderr actually usable on Windows
without changing subsystem. Behind the existing `debugMode` setting if desired.

**P2 — optional `--debug` CLI flag.**
Only convenience: pre-set `debugMode` (key already exists) and force the Logs dock open.
Existing Shift+Connect mechanism stays the primary user path — **preserve it unchanged**.

Not to do: no new logging framework, no per-module loggers, no log level config UI — the
original severity model (RBM_*) plus `debugMode` is sufficient for agent-facing diagnostics.

## 7. Verification notes

All findings verified against the checked-out sources cited by path:line above
(2026-12-05, branch `checkpoint/modernization-phase-2`, clean tree except this document).
No application source modified; nothing committed.
