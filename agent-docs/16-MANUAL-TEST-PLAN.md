# 16 — Manual Exploratory Test Plan (task #25)

**Purpose:** scripted pass for the human exploratory run on the Release
Candidate (Draft `v2.0.0-rc.1`, tag publishes only after approval).
**Environment:** Windows 10 or 11 x64 (preferably a clean VM — task 21),
dev MongoDB containers `rmg-smoke-42/50/60/70/80/90` (127.0.0.1:27142–27190)
or any reachable server. Record PASS/FAIL + screenshot per scenario; append
new findings to `agent-docs/15-DEFECT-TRIAGE.md` as D-16+.

## Preconditions

1. Install/extract: NSIS installer (when CI provides it) **or** portable ZIP
   (self-contained: Qt, OpenSSL, driver DLLs, `bridge\bridge.js`, notices).
2. Fresh machine/profile preferred (first-run path). Keep a legacy Robo 3T
   1.4.4 config available for the migration scenario.
3. Server reachable at `mongodb://127.0.0.1:27142` (no auth) and, if
   available, an auth-enabled instance for credential scenarios.

## Scenarios

### A. First run & startup (gates D-2, D-7)
1. Launch `robo3t.exe` (installer or ZIP) with no prior config.
   **PASS:** EULA dialog appears; no crash, no "…dll was not found" dialog.
2. Accept EULA. **PASS:** main window opens; `~/.3T/robo-3t/2.0/robo3t.json`
   created; Settings→General shows version 2.0.0.
3. View → Logs (Ctrl+L): panel opens. **PASS:** log entries visible;
   (LogSink file log — verify per the logging session's spec when it lands).

### B. Connection (gates D-4)
4. Create connection → `mongodb://127.0.0.1:27142` → Test. **PASS:** all
   stages green (SSH skipped, connection, auth n/a, list).
5. Connect. **PASS:** server/collections tree renders; version shown (4.2.24).
6. Repeat on 27190 (9.0.8). **PASS:** tree renders on the newest server.
7. Auth-enabled instance: saved connection with wrong password fails with a
   clear error; correct password connects. Re-enter a legacy-migrated
   connection's password once. **PASS:** documented re-entry behaves as notes
   promise (D-4).

### C. Shell / mongosh integration (Task 17 regression in GUI)
8. Open shell on 4.2: `db.version()` → **PASS:** returns 4.2.24.
9. `db.getSiblingDB('rc_test').items.insertOne({n:1})` then
   `countDocuments({})` → **PASS:** 1. Refresh tree → collection visible.
10. `print('hello')` → **PASS:** output in shell result area (no crash —
    undefined completion value regression).
11. Long-running script (`while(true){sleep(100)})`) → press stop.
    **PASS:** script aborts; **session still usable** afterwards (execute
    `1+1` → 2); other shell tabs unaffected (D-9/D-10 context check).
12. Connect second shell to a different server, stop the first again.
    **PASS:** second session unaffected.

### D. Legacy behaviors (parity spot-checks per `18-SHELL-PARITY.md`)
13. Document view: insert/edit/delete a document via GUI. **PASS:** changes
    persist (verify via fresh query).
14. Indexes view: create + drop an index. **PASS.**
15. SSH tunnel connection (if an SSH target exists): connect + query.
    **PASS:** tunnel errors surface in dialog/panel (D-8: check panel).
16. Autocomplete: type `db.` in shell. **PASS:** legacy suggestions appear
    (D-5: engine is legacy by design for the RC).

### E. Packaging artifacts
17. ZIP: extract to a clean directory, launch with no vcpkg/Node on PATH.
    **PASS:** starts (self-contained), EULA → main window.
18. NSIS installer (when CI provides it): install → launch → uninstall.
    **PASS:** clean install/uninstall, Start-menu entry.
19. `THIRD-PARTY-NOTICES.txt` present next to the binary; `SHA256SUMS.txt`
    hashes match the downloaded files (`Get-FileHash`).

### F. Exploratory (freeform, 30–60 min)
20. Server with auth (SCRAM), replica set connection string, large result
    set paging, JSON document editing, index/aggregate UI paths, tab
    management, settings dialog round-trip, app restart preserves UI state.

## Reporting

- PASS/FAIL per scenario + screenshot; FAILs append to
  `15-DEFECT-TRIAGE.md` (D-16+) with severity and repro steps.
- A clean-VM run of A–E doubles as task #21 evidence (attach VM snapshot
  or screenshots).
