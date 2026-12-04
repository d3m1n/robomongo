# Logging Implementation Progress

**Task:** Comprehensive logging and diagnostics (P0 → P1 → P2)
**Branch:** `checkpoint/modernization-phase-2`
**Date:** 2026-12-05 (evening)
**Git policy:** NO commits (user restriction §14) — all work stays uncommitted in the
working tree; foreign commits from parallel sessions (`8514a9ce`…`e321a86d`) preserved.

---

## Stage 1 — Mandatory audits

### Source audit
Starting point: `agent-docs/LOGGING-AND-DIAGNOSTICS-AUDIT.md`; all findings re-verified
against fresh reads of Logger.h/.cpp, SingletonPattern.hpp, LogWidget, MainWindow,
MongoWorker, SshTunnelWorker, ssh/log.c, ConnectionsDialog/ConnectionDiagnosticDialog,
SettingsManager, ShellAdapter, main.cpp. Confirmed: no file persistence, no Qt message
routing, OUT frames dropped, `ex.what()` discarded, Shift+Connect workflow intact.

### Logger initialization safety audit (task §3) — source-verified

1. `LazySingleton::instance()` (`SingletonPattern.hpp:51-55`) = function-local static
   → C++11 thread-safe lazy init, destroyed at static destruction.
2. `Logger` ctor used only QtCore (`QFile`, `QDir::tempPath()`) — no QApplication
   requirement, no GUI objects, no parent, no event-loop dependency.
3. Signal emission safe from any thread (queued to main-thread receivers).

**Safety verdict:** direct early initialization IS safe → **no bootstrap buffer needed**;
the file sink opens lazily at the first message, so pre-QApplication failures persist
(unit test `WorksWithoutQApplication` proves it).

**Qt handler risks addressed:** recursion via `QFile`-failure warnings → `thread_local`
re-entrancy guard (test `RecursionIsGuarded`); shutdown → relay holds `shared_ptr<LogSink>`,
`~Logger` deliberately does NOT close the sink (late shutdown messages persist; last owner
releases at exit); multi-thread → `QMutex` in sink (test `ConcurrentWritesAreLineSafe`).

### Additional root cause found during testing (evidence-driven)
`QFile::write()` on a `QFile` wrapping the shared CRT `FILE*` **silently discards bytes**
(repro: `C:\Users\ademin\AppData\Local\Temp\opencode\logsink_repro\repro.cpp` — QFile::write
returns 18, OS file size stays 0; CRT `fprintf` on the same FILE* works: 16 bytes land and
are readable while the handle is open). Fix: on Windows the sink writes via CRT `fwrite`
on an unbuffered (`_IONBF`) stream opened with `CreateFileW(FILE_APPEND_DATA,
FILE_SHARE_READ|WRITE|DELETE)` + `_open_osfhandle`/`_fdopen`. Side benefit: the log is
tail-able while the application runs.

## Stage 2 — P0 implementation ✅
- [x] `core/utils/LogSink.h/.cpp` — open/write/rotate/mutex/failure-safe, maxBytes injectable
- [x] `Logger` writes every accepted message to the file; dead `%TEMP%` delete removed
      (startup no longer deletes previous logs); format `[ts] [SEV] [tid] msg`
- [x] Qt relay installed first-thing in `main()` (before SSH init)
- [x] Startup milestones + try/catch: SSH init, mongo/transport init, EULA/style/MainWindow —
      every failure logged, non-zero exit preserved (`return 1` + cleanup)
- [x] Console attach: `AttachConsole(ATTACH_PARENT_PROCESS)` + CONOUT$ redirect +
      `SetConsoleOutputCP(CP_UTF8)`; best-effort, no-op for normal launches
- [x] `--debug`: session-only override `SettingsManager::setDebugModeForSession` (NOT
      persisted; `convertToMap()` untouched) + `MainWindow::showLogsPanel()`

## Stage 3 — P1 implementation ✅
- [x] `MongoWorker::init()` wires `setOutputCallback` (stdout→RBM_INFO, stderr→RBM_ERROR,
      sent from worker thread via existing `sendLog`/EventBus); cleared in `~MongoWorker`
- [x] `ShellAdapter::handleProcessOutput` fills `stderrText` for `stream:"stderr"` frames
      (bridge.js contract), stdout otherwise
- [x] `MainWindow.cpp` connection catch: full `ex.what()` → `sendLog(RBM_ERROR)`;
      generic user-facing box preserved
- [x] SSH: no functional changes; all SSH callback messages persist via the Logger funnel

## Stage 4 — Tests ✅ (`src/robomongo/core/utils/LogSink_test.cpp`, QtCore-only, NO QApplication)
- [x] WritesAndFormatsLines — file creation, single-line termination
- [x] RotationKeepsOneGeneration — limit 64 B, `.log.1` generation kept
- [x] ConcurrentWritesAreLineSafe — 8×200 threads, exact line count, no interleaving
- [x] OpenFailureDisablesSinkSafely — invalid path → disabled, writes are no-op
- [x] RoutesSeveritiesAndContext — DEBUG/INFO/WARN/ERROR mapping + file:line context
- [x] RecursionIsGuarded — real nested delivery via probe (nested dropped)
- [x] SinkOutlivesLoggerStyleOwner — relay shared_ptr keeps sink usable
- [x] WorksWithoutQApplication — pre-QApplication logging persists
- [x] CMake: `LogSink.cpp` in `robo_unit_tests_impl`, `LogSink_test.cpp` in the exe

## Stage 5 — Verification evidence
```
cmake --build --preset ninja-release-tests -> exit 0
robo_unit_tests.exe                        -> 10/10 PASSED (2 pre-existing + 8 new)
cmake --build --preset ninja-release-fast  -> exit 0 (robo3t.exe, 2 786 304 B)
cmake --build --target install             -> exit 0
verify-install-closure.ps1                 -> CLOSURE OK (44 binaries)
build-shell-smoke.ps1 (MongoDB 4.2)        -> ALL PASS, exit 0 (OUT-frame change safe)
runtime launch (install tree)              -> ALIVE, real window HWND=528716, 43.6 MB
runtime launch --debug                     -> ALIVE, window; log lines:
   [INFO] Robo 3T starting (version 2.0.0) [--debug session]
   [INFO] Debug mode enabled for this session (--debug)
   [INFO] Startup complete
log file                                   -> %TEMP%\robo3t.log created & written (see docs/Logging.md)
```

## Deviation from the task text (recorded)
- Task said `%TEMP%/robomongo.log`; the implementation uses the existing product macro
  (`PROJECT_NAME_LOWERCASE`) → actual file is **`%TEMP%\robo3t.log`** — consistent with the
  current product name (Robo 3T) and the historical Logger code. Documented in docs/Logging.md.
- Qt messages go to file + OutputDebugString, deliberately **not** to the GUI panel
  (no GUI code from the message handler; no panel flooding). §4 requirement
  "route into the application logging system" is met via the persistent channel.

## Known limitations
- Console-attached launch verified only for the no-parent-console path (graceful no-op);
  parented-console path is code-reviewed but not machine-verified (needs interactive terminal).
- Runtime SSH-verbose and failing-GUI-connection log lines were not exercised end-to-end
  (require interactive GUI actions); their code paths route through the verified Logger funnel.
- Pre-existing project context: Draft Release `v2.0.0-rc.1` exists on GitHub from a parallel
  session; my changes are uncommitted and not part of its assets — regenerate assets after
  landing if desired (`gh release upload --clobber`).

## Remaining work
None in scope.
