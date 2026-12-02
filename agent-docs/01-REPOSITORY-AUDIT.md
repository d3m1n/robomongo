# 01 — Repository Audit

## Purpose

Establish what is actually present in this fork before proposing changes. Do not infer the fork's state from upstream documentation alone.

## Phase 0 deliverables

Create `audit/` with:

- `repository-inventory.md`
- `dependency-inventory.csv`
- `build-baseline.md`
- `test-baseline.md`
- `security-baseline.md`
- `feature-inventory.md`
- `shell-runtime-analysis.md`
- `modernization-risks.md`
- `architecture-proposal.md`
- `adr/0001-modernization-direction.md`

## Required inspection

### Repository and history

- Confirm default branch, latest commit, tags, submodules, Git LFS usage, remotes, and uncommitted changes.
- Record upstream relationship and determine how to track upstream changes safely.
- Identify local changes already present in the fork.
- Inspect license, copyright notices, third-party notices, and redistribution obligations.
- Do not rewrite Git history.

### Source layout

Inventory all top-level directories and identify:
- application entry point and lifecycle;
- Qt version and modules;
- C++ standard and compiler assumptions;
- MongoDB shell source and embedded runtime;
- MongoDB C++ driver or legacy client APIs;
- JavaScript engine and shell bindings;
- connection management, TLS, SSH, and authentication;
- BSON/JSON serialization and extended JSON handling;
- UI models, views, editors, and result rendering;
- settings/profile persistence and migration;
- import/export code;
- tests, fixtures, and test data;
- packaging and installer scripts.

For each major subsystem, record key files, responsibilities, dependencies, tests, and risk.

### Build baseline

Attempt a clean build in a reproducible Windows x64 environment. Record:
- exact Windows runner/image;
- Visual Studio and MSVC version;
- CMake/SCons/Python versions as applicable;
- Qt version and modules;
- OpenSSL, libssh2, QScintilla and other native dependency versions;
- environment variables;
- exact commands;
- failures and workarounds;
- output binary location and runtime dependency list.

Do not upgrade dependencies during baseline collection. First prove what the current tree can build.

### Existing behavior baseline

Create a feature inventory from source code, UI menus, docs, tests, and manual execution. For every feature include:
- feature name;
- entry point in UI;
- implementation files;
- server commands/APIs used;
- tests present;
- current observed status;
- regression importance.

### Shell analysis

Determine exactly how the old shell is embedded:
- process or in-process library;
- JavaScript engine;
- thread model;
- command dispatch;
- output/event transport;
- cancellation and timeout behavior;
- BSON conversion;
- editor completion and help;
- shell startup scripts and user rc files;
- shell history and persistence;
- shell-to-GUI interaction.

Compare this contract with the supported `mongosh` integration options. Do not assume `mongosh` can be embedded as a library.

### Dependency and license audit

For every direct and transitive dependency, record:
- name, version, source URL, license;
- static/dynamic linkage;
- maintenance/EOL status;
- known vulnerabilities;
- build reproducibility;
- redistribution constraints;
- replacement or upgrade recommendation.

Use automated dependency scanners where practical, but manually validate license and binary redistribution terms.

## Audit rules

- Cite source paths and line numbers where practical.
- Distinguish verified facts from hypotheses.
- Never delete code or dependencies during the audit.
- Do not claim a clean build if the build was not run from a clean checkout.
- Do not hide failing tests.
- Flag any GPL and third-party license obligations before release.

## Exit criteria

Phase 0 is complete only when the maintainer can answer:
1. Can the current application be built?
2. Which subsystems block MongoDB 4.2+?
3. What prevents a `mongosh` integration?
4. Which existing features are at risk?
5. What is the minimum viable modernization architecture?
6. What are the estimated engineering risks and staged milestones?

No broad implementation begins before these outputs are reviewed.
