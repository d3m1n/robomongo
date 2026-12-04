# Logging and Diagnostics

How the modernized Robo 3T logs, where to find logs, and how to collect them for bug reports.

## Architecture

One logging system, three channels. Everything funnels through the existing `Logger`
singleton (`src/robomongo/core/utils/Logger.h/.cpp`) — no second framework.

```
 producers                        funnel                    channels
 ------------------------------   -----------------------   ---------------------------
 LOG_MSG()      (main thread)  -> Logger::print()       -> 1) %TEMP%\robo3t.log  (persistent)
 sendLog()      (worker/event) ->    | emit printed()   -> 2) Logs dock (Ctrl+L, GUI)
 ShellAdapter errors -> Result  ->    |                  -> 3) OutputDebugString (debuggers)
 SSH callback (SshTunnelWorker) ->    v
 Qt qWarning/qCritical/...      -> qtMessageRelayHandler -> file + OutputDebugString only
```

- **Persistent file** — `LogSink` (`core/utils/LogSink.h/.cpp`): mutex-protected appends,
  unbuffered CRT stream opened with full Windows sharing (the file can be read/tail'ed while
  the app runs), automatic rotation to `robo3t.log.1` at 5 MB, self-disabling on any I/O
  failure (logging never crashes the app).
- **Logs dock** — unchanged legacy UI (`LogWidget`), timestamped and color-coded.
- **Qt message relay** — `qInstallMessageHandler` routes `qDebug/qInfo/qWarning/qCritical`
  into the file + `OutputDebugStringA` with severity mapping (DEBUG/INFO/WARN/ERROR/ERROR),
  source location and category. Recursion-safe (`thread_local` guard); Qt fatal still aborts.
- **MongoDB / connection errors** — `MongoWorker` and `MainWindow` forward failure details
  (including `ex.what()`) via `sendLog(..., RBM_ERROR, ...)`.
- **mongosh** — shell `print()` output (OUT frames) reaches the log: stdout as INFO,
  stderr as ERROR (`ShellAdapter` tags frames by stream; `MongoWorker` wires
  `setOutputCallback` and clears it on teardown).
- **SSH** — Shift+Connect (or Shift+Enter in the connections dialog) switches the SSH
  subsystem to verbose logging and opens the Logs dock; all SSH callback messages now also
  persist to the file.
- **Startup** — `main()` installs the relay before anything else and logs milestones
  (version, SSH init, transport layer, EULA/style/MainWindow, "Startup complete").
  Failures at any stage are caught, logged and exit non-zero — the log explains a silent
 -looking exit even when no window ever appeared.

## Log file

| | |
|---|---|
| Location | `%TEMP%\robo3t.log` (name from the build's `PROJECT_NAME_LOWERCASE`) |
| Rotation | at 5 MB → current becomes `robo3t.log.1` (one generation kept) |
| Format | `[yyyy-MM-dd hh:mm:ss.zzz] [SEVERITY] [thread 0x…] message` |
| Encoding | UTF-8, readable while the app runs |

Line example:

```
[2026-12-04 22:58:17.646] [INFO] [0xe38] Robo 3T starting (version 2.0.0)
```

## Debug / console

- `robo3t.exe --debug` — session-only debug mode (not saved to settings) + the Logs dock
  opens automatically at startup.
- Launched from a terminal (PowerShell/cmd), the app attaches to that console and SSH
  core / `debugLog` output is additionally visible there. Launched normally (Explorer), no
  console window is created.

## Sensitive data

Passwords, private keys and tokens are never logged. Credential-bearing URIs are redacted
(`user:***@`) on adapter paths (`ShellAdapter::redactUri`); connection errors log host and
failure reason only. mongosh `print()` output is the user's own script output.

## Reporting a bug

Attach `%TEMP%\robo3t.log` (and `robo3t.log.1` if present) plus the exact steps. If the app
does not start, the log still contains the startup trace up to the failure point.
