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

## 13. Engineering Safeguards (Required by Project Policy)

The following safeguards are MANDATORY and enforce the skills installed in `.opencode/skills/`. Violations are process failures.

### 13.1 Systematic Debugging Before Retry (skill: systematic-debugging)

**Rule**: ALWAYS find root cause before attempting fixes. Symptom fixes are failure.

**Iron Law**: `NO FIXES WITHOUT ROOT CAUSE INVESTIGATION FIRST`

When a command fails, test fails, or build breaks:
1. **Read error messages completely** — stack traces, line numbers, error codes
2. **Reproduce consistently** — exact steps, every time
3. **Check recent changes** — `git diff`, recent commits, dependency changes
4. **Gather evidence at component boundaries** — log inputs/outputs at each layer
5. **Trace data flow backward** — where does bad value originate?

**Red Flags — STOP and follow process:**
- "Quick fix for now, investigate later"
- "Just try changing X and see if it works"
- "Add multiple changes, run tests"
- "Skip the test, I'll manually verify"
- "It's probably X, let me fix that"
- "One more fix attempt" (after 2+ failures)

**If 3+ fixes failed**: Question the architecture — STOP and discuss with human partner before attempting more fixes.

### 13.2 No Repeated Identical Commands Without Changed Condition

**Rule**: Maximum two attempts before root-cause investigation.

| Attempt | Action Required |
|---------|----------------|
| 1st failure | Gather evidence, form hypothesis |
| 2nd failure | Test hypothesis with minimal change |
| 3rd failure | **STOP** — full root cause investigation required |

Running the same failing command 3+ times without changing anything is prohibited.

### 13.3 Test-First Development for Bug Fixes (skill: test-driven-development)

**Iron Law**: `NO PRODUCTION CODE WITHOUT A FAILING TEST FIRST`

For EVERY bug fix:
1. Write failing test reproducing the bug (RED)
2. Watch it fail for the expected reason
3. Write minimal code to pass (GREEN)
4. Run test, confirm pass
5. Refactor if needed (REFACTOR)

**Red Flags — STOP and start over:**
- Code before test
- Test passes immediately (didn't watch it fail)
- "I'll write tests after"
- "Already manually tested it"
- Rationalizing "just this once"

### 13.4 Independent Code Review for Significant Changes (skills: reviewing-local-changes, receiving-code-review)

**Rule**: No significant change lands without review.

**Significant changes include:**
- Adapter interface changes (IMongoAdapter, IShellAdapter)
- Build system changes (CMakeLists.txt, vcpkg.json)
- Security-relevant code (auth, TLS, credential handling)
- MongoDB compatibility logic
- Cross-platform or cross-version behavior changes

**Review Process:**
1. Spec compliance review first (does code match requirements?)
2. Code quality review second (patterns, correctness, maintainability)
3. Security review third (when task touches security-relevant code)

**Sub-agent workflow** (skill: subagent-driven-development):
- Fresh implementer sub-agent per task
- Spec reviewer sub-agent confirms compliance
- Code quality reviewer sub-agent approves
- Security reviewer sub-agent blocks on Critical/High findings
- All reviews must pass before task marked complete

### 13.5 Real Build and Test Evidence Before Declaring Completion (skill: verifying-before-completion)

**Iron Law**: `NO COMPLETION CLAIMS WITHOUT FRESH VERIFICATION EVIDENCE`

**Before ANY completion claim:**
1. Identify the command that proves the claim
2. Run the FULL command fresh
3. Read complete output, check exit code, count failures
4. Verify output confirms the claim
5. ONLY THEN make the claim with evidence

**Not sufficient as evidence:**
- Previous test run
- "Should pass"
- Linter passing (≠ compiler)
- Agent success reports
- Partial verification

**Required evidence by claim type:**
| Claim | Required Evidence |
|-------|------------------|
| Tests pass | Test command output: 0 failures |
| Build succeeds | Build command: exit 0, executable produced |
| Bug fixed | Original symptom test: passes |
| Regression covered | Red-green cycle verified |
| MongoDB compatible | Integration test matrix: ALL PASS on 4.2-9.0 |
| Clean machine works | Fresh VM install + launch + connect + query |

### 13.6 No Claiming Success Without Verification

**Red Flags — STOP:**
- Using "should", "probably", "seems to"
- Expressing satisfaction before verification ("Great!", "Perfect!", "Done!")
- About to commit/push/PR without verification
- Trusting agent success reports
- Relying on partial verification

**Verification Checklist (from skill: verifying-before-completion):**
```
Completion gate:
- [ ] Each material claim matched to evidence observed after final change
- [ ] Every acceptance item in session todo list complete
- [ ] Every open Hunk review thread handled or reported
- [ ] Background processes stopped
- [ ] Affected callsites, tests, docs, generated artifacts updated
```

If any item is blocked, report work remains — do not claim completion.

## Build Optimization and Execution Rules

This section is MANDATORY for every agent and developer working in this repository. Its purpose is to eliminate wasted full rebuilds, redundant dependency operations, and unverified optimization claims.

### Incremental build by default

- Always use incremental builds during normal development.
- Build only the affected targets (for example `robo3t`, `robomongo_adapters`, unit-test targets) instead of the entire project whenever possible.
- Never rebuild the entire project after every source change.
- Never use clean-first builds and never delete build directories as a routine operation. A clean rebuild is justified only when build-system evidence shows stale state that incremental rebuild cannot fix (for example a corrupted toolchain cache), and this justification must be recorded.
- Preserve existing compiler and dependency caches (MSVC, vcpkg binary cache, CMake configure caches).

### Build repetition prevention

- Before starting a build, check whether source files, generated files, dependencies, or build configuration have actually changed since the last successful build (for example with `git status --short` and knowledge of the files just edited).
- Do not repeat an identical successful build if nothing relevant has changed. Verify staleness instead of rebuilding.
- Do not execute the same failed build command more than twice without investigating its root cause (this also enforces section 13.2).
- After a failed build, read the actual compiler/linker error, identify the cause, apply a targeted fix, and only then retry.
- Never repeat a command simply because the previous result was unexpected.
- Record the last successful build configuration (preset, build directory, generator, config) and the set of affected targets so subsequent agents reuse them instead of rediscovering them. Current state is tracked in `agent-docs/13-BUILD-WORKFLOW.md`.

### Dependency management

- Do not run `vcpkg install` manually if dependency manifests (`vcpkg.json`), triplets, overlays, and toolchain configuration have not changed and dependencies are already installed. In manifest mode, CMake re-checks the manifest automatically on configure.
- Reuse the vcpkg binary cache (`%LOCALAPPDATA%\vcpkg\archives` by default on Windows) for all installs.
- Do not reinstall or rebuild unchanged dependencies.
- Never delete dependency caches (`vcpkg_installed` trees, vcpkg binary archives, compiler caches) without explicit technical justification recorded in the execution log.

### Verification levels

Three verification levels are defined. Select the cheapest level that validates the change.

**FAST** (default development mode)
- Build only affected targets.
- Run focused tests related to the changes.
- No full rebuild.
- No unnecessary dependency installation.

**NORMAL**
- Incremental application build.
- Run affected test suites.
- Verify integration with dependent components (for example adapters library + application link).

**FULL**
- Full application build.
- All relevant automated tests.
- Packaging and release validation.
- Use at logical milestones and before release, not after every edit.

FAST is the default development mode. Escalate to NORMAL when crossing component boundaries and to FULL only at milestones, release preparation, or build-system changes.

### Progress verification

- Measure actual build duration (wall-clock) for each build performed.
- Record what was rebuilt and what was reused.
- Verify incremental builds actually skip unchanged compilation units (inspect build output: unchanged `.cpp` files must not be recompiled).
- Never claim a build optimization without measurements taken on the real environment. Numbers without evidence are prohibited (see also section 7).

---

**Final rule: Your job is to finish the project. Do not stop just because you have finished the current step.**
