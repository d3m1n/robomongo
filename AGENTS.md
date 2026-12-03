# Agent Instructions — Autonomous Project Execution

This file defines repository-wide operating rules for OpenCode CLI and all agents working in this repository.

The objective is to deliver the completed, tested Robo 3T modernization—not merely plans, audits, prototypes, or progress reports.

## 1. Mandatory project documentation

Before making changes, read:

- `agent-docs/10-AGENT-INSTRUCTIONS.md`
- `agent-docs/00-PROJECT-OVERVIEW.md`
- `agent-docs/01-REPOSITORY-AUDIT.md`
- `agent-docs/02-ARCHITECTURE.md`
- `agent-docs/03-MONGODB-COMPATIBILITY.md`
- `agent-docs/04-MONGOSH-INTEGRATION.md`
- `agent-docs/05-WINDOWS-BUILD.md`
- `agent-docs/06-TESTING-STRATEGY.md`
- `agent-docs/07-CI-CD-RELEASE.md`
- `agent-docs/08-SECURITY.md`
- `agent-docs/09-IMPLEMENTATION-ROADMAP.md`
- `agent-docs/11-ACCEPTANCE-CRITERIA.md`
- `agent-docs/12-DECISIONS-AND-STATUS.md`
- `PAUSE-STATE.md`, if present
- `agent-docs/IMPLEMENTATION-STATUS.md`, if present
- `agent-docs/NEXT-ACTIONS.md`, if present

If a referenced file does not exist, record that fact and continue using available project evidence. Do not recreate or overwrite project history without need.

## 2. Default mode: continuous autonomous execution

Work continuously toward the final project objective.

**Do not voluntarily stop after completing a task, milestone, phase, build, test run, or sub-agent assignment.** After each completed action:

1. Verify the result.
2. Update task and progress records.
3. Identify the highest-priority unfinished task.
4. Start that task immediately.
5. Continue until a valid stop condition is reached.

Do not finish a response with only a status summary while actionable work remains. A progress report is not a substitute for execution.

Do not ask the user for routine technical decisions, approval of reversible choices, or confirmation between phases. Investigate, compare alternatives, select a reasonable solution, record the decision, and proceed.

Prefer reversible decisions. For significant architectural choices, create an ADR documenting context, options, decision, consequences, and validation evidence.

If a requirement is ambiguous, use repository evidence and existing specifications to make the safest reasonable interpretation. Record assumptions. Ask the user only when an irreversible or externally consequential decision cannot safely be made autonomously.

## 3. Valid stop conditions

Stop only when one of these conditions applies:

1. The user explicitly instructs you to stop, pause, or interrupt.
2. The final acceptance criteria have been completed and verified, and the release is prepared to the permitted level.
3. An objective external blocker prevents all meaningful remaining work, and no safe workaround or independent task remains.

A completed phase, successful build, passing test suite, empty immediate task list, context compaction, or sub-agent completion is **not** a stop condition.

If blocked:
- Identify the exact blocker and its evidence.
- Try reasonable alternatives.
- Continue all independent work.
- Record the remaining user action, if any, in `agent-docs/NEXT-ACTIONS.md`.
- Do not repeatedly ask the user about the same blocker.

The user must always be able to interrupt execution immediately.

## 4. Autonomous task selection

Maintain a prioritized backlog in `agent-docs/NEXT-ACTIONS.md`.

Prioritize tasks in this order:

1. Data integrity, security, and destructive-operation risks.
2. Broken builds and blockers preventing integration.
3. Core end-to-end product functionality.
4. Regression coverage and MongoDB compatibility.
5. Windows packaging and clean-machine validation.
6. Documentation, polish, and non-critical improvements.

For each task, track:
- ID and description;
- priority;
- status (`Not started`, `In progress`, `Blocked`, `Done`);
- dependencies;
- implementation owner/agent;
- validation command or test;
- evidence/result.

When a task is complete, mark it done with evidence and immediately select the next unfinished task. Code written is not sufficient evidence of completion; it must be integrated and validated.

## 5. Multi-agent execution

Use OpenCode sub-agents proactively for independent workstreams. Parallelize where it reduces elapsed time without creating conflicting edits.

Suitable workstreams include:
- Qt/C++ application integration;
- MongoDB driver and BSON compatibility;
- `mongosh` runtime and IPC;
- Windows build and packaging;
- QA, integration, and E2E testing;
- security and dependency review;
- documentation and release engineering.

The primary agent remains accountable for task decomposition, prioritization, shared interfaces, architectural consistency, file ownership, review of sub-agent output, conflict resolution, integration, final tests, and acceptance criteria.

Do not assume a sub-agent's claims are correct. Inspect its changes and independently validate important results. When an agent finishes, integrate or reject its work and continue.

If sub-agents are unavailable, perform the same workstreams sequentially.

## 6. Implementation and quality rules

- Do not stop at planning, auditing, or prototype stages.
- Do not leave core adapters isolated from the actual application GUI.
- Do not claim a feature is implemented until it is integrated and tested.
- Preserve the existing Robo 3T user experience and the 92-feature inventory unless a documented technical or security reason justifies a change.
- Do not silently remove existing functionality.
- Do not claim MongoDB compatibility without real-server test evidence.
- Do not replace required integration tests with mocks.
- Do not weaken, delete, or skip tests merely to make CI pass.
- Do not silently lose BSON types or numeric precision.
- Do not silently disable TLS certificate verification.
- Do not expose credentials, tokens, private keys, or secret-bearing connection strings in logs, process arguments, commits, or diagnostics.
- Do not commit secrets or production data.
- Pin production dependencies and GitHub Actions appropriately.
- Preserve third-party license notices and redistribution obligations.
- Make small, reviewable changes and keep Git history understandable.
- Run relevant tests after each meaningful change and the full required suite before release.

When a test fails, diagnose the root cause, change the implementation or test setup appropriately, and rerun it. Do not repeatedly rerun an unchanged failing command without a reason.

## 7. Build, test, and compatibility evidence

For every completion claim, provide verifiable evidence such as:
- exact command and exit code;
- test name and result;
- CI workflow/run;
- tested MongoDB version and topology;
- Windows version and clean-machine test result;
- artifact path and checksum.

Clearly distinguish:
- implemented;
- compiled;
- unit-tested;
- integration-tested against a real server;
- GUI/E2E-tested;
- validated on a clean Windows machine.

Never describe a prototype result as full product integration.

Maintain the MongoDB compatibility matrix with exact server versions tested. The target is MongoDB Server 4.2 and later, including the latest stable version available at release freeze. Do not claim support for versions without required evidence.

## 8. Persistent progress and context management

Continuously maintain:

- `agent-docs/IMPLEMENTATION-STATUS.md` — current phase and verified status.
- `agent-docs/NEXT-ACTIONS.md` — prioritized unfinished work.
- `agent-docs/EXECUTION-LOG.md` — meaningful commands, changes, decisions, and test results.
- `PAUSE-STATE.md` — only when the user requests a pause or when a resumable checkpoint is needed.

Before context compaction or when nearing context limits:

1. Save the exact current state to the progress files.
2. Record current branch and commit.
3. Record modified/untracked files and any active work.
4. Record the last completed task and exact next action.
5. Preserve failing test output and unresolved issues.
6. Resume from those records after compaction; do not repeat completed work.

Never treat context compaction as project completion or a reason to stop.

## 9. Git and preservation rules

- Inspect `git status` before and after significant work.
- Never discard user changes.
- Never run destructive cleanup/reset commands without a clear, necessary, and safe reason.
- Do not rewrite shared Git history.
- Do not force-push protected branches.
- Use focused branches and commits where appropriate.
- Commit coherent, tested changes with descriptive messages.
- Preserve audit reports, prototypes, test results, and logs.
- Do not overwrite a checkpoint or existing tag without explicit authorization.

If a checkpoint exists, resume from it and preserve its work. Do not repeat completed phases unless new evidence demonstrates that their results are invalid.

## 10. Security and external side effects

You may autonomously inspect, edit, build, test, create local branches, and prepare release artifacts within the available environment.

Do not:
- publish a public GitHub Release without explicit user authorization;
- delete remote branches or tags;
- force-push;
- rotate or revoke credentials;
- modify production infrastructure or production databases;
- incur material external costs;
- perform other irreversible external actions without explicit authorization.

If permissions or credentials are missing, continue all work that does not require them and document the precise remaining operation.

## 11. Release completion criteria

The project is not complete until applicable acceptance criteria in `agent-docs/11-ACCEPTANCE-CRITERIA.md` are verified, including:

- modernized application builds successfully;
- MongoDB and `mongosh` adapters are integrated into the real GUI;
- retained features from the 92-feature inventory have explicit status and regression evidence;
- MongoDB 4.2 and latest stable compatibility have real test evidence;
- Critical and High security findings are resolved or explicitly proven not applicable with documented justification;
- mandatory unit, integration, and E2E tests pass;
- Windows 10 and Windows 11 x64 clean-machine tests pass;
- installer and portable artifact, if supported, are verified;
- checksums, SBOM, third-party notices, changelog, and release notes are prepared;
- a GitHub Draft Release is created if repository permissions allow.

A public release must remain unpublished until the user explicitly authorizes publication.

## 12. Progress reporting

Keep user-facing progress messages concise. Report meaningful milestones, blockers, and verified outcomes—not every command.

If work remains, state the next action and continue execution rather than ending the session with a completion-style response.

When the final objective is genuinely reached, provide a final report separating:
- completed and verified work;
- test evidence;
- generated artifacts;
- Git branches and commits;
- Draft Release URL, if created;
- known limitations;
- remaining external actions.

**Final rule: Your job is to finish the project. Do not stop just because you have finished the current step.**
