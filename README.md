# Robo 3T Modernization — Agent Documentation Pack

This documentation defines a staged modernization of the `d3m1n/robomongo` fork.

## Objective

Deliver a tested, publicly released Windows x64 desktop build that preserves the recognizable Robo 3T workflow and supports MongoDB Server 4.2 and later, including the latest stable MongoDB Server version available at the release freeze.

## Product decisions

- Product identity: keep **Robo 3T** during the modernization; design branding as configurable so a future rename does not require architectural changes.
- UI: preserve the existing Robo 3T user experience wherever practical.
- Architecture: refactor internals where needed; do not preserve obsolete implementation choices merely for compatibility.
- Shell: migrate to the official modern `mongosh` runtime, subject to a proof-of-concept and an explicit integration design.
- Platforms: Windows 10 and Windows 11, x64 only.
- Scope: preserve existing user-facing functionality unless the audit proves a feature is obsolete, unsafe, or technically infeasible. Any removal requires a written decision.
- Delivery: GitHub Actions CI, automated tests, Windows packaging, Draft GitHub Release, then human approval for publication.
- Execution: staged, multi-agent workflow with a single coordinating agent and explicit hand-offs.

## Important repository facts

The upstream Robo 3T project is a Qt/C++ desktop application that embeds the legacy MongoDB `mongo` shell. Its last published product line was Robo 3T 1.4.x and its embedded shell was MongoDB 4.2-era. The upstream project explicitly explained that moving to `mongosh` would require substantial engineering because `mongosh` is a Node.js-based client and the old shell was central to the application.

This means the first phase is an evidence-based repository audit and technical feasibility study, not immediate broad code changes.

## How to use this pack

1. Place this directory at the repository root (or merge its files into the existing `agent-docs/` directory).
2. Read `agent-docs/10-AGENT-INSTRUCTIONS.md` first.
3. Run Phase 0 only. Do not start the implementation until the audit and architecture decision record are reviewed.
4. Maintain `agent-docs/IMPLEMENTATION-STATUS.md` as work progresses.
5. Update the compatibility matrix only with tested evidence.

## Document index

| File | Purpose |
|---|---|
| `00-PROJECT-OVERVIEW.md` | Product goal, scope, principles |
| `01-REPOSITORY-AUDIT.md` | Required source-code and dependency audit |
| `02-ARCHITECTURE.md` | Target architecture and design constraints |
| `03-MONGODB-COMPATIBILITY.md` | Server support policy and feature matrix |
| `04-MONGOSH-INTEGRATION.md` | Shell migration requirements and proof of concept |
| `05-WINDOWS-BUILD.md` | Windows build, packaging, runtime requirements |
| `06-TESTING-STRATEGY.md` | Test pyramid and real-server test requirements |
| `07-CI-CD-RELEASE.md` | GitHub Actions and release gates |
| `08-SECURITY.md` | Security, supply chain, secrets, vulnerability policy |
| `09-IMPLEMENTATION-ROADMAP.md` | Phased delivery and agent workstreams |
| `10-AGENT-INSTRUCTIONS.md` | Main autonomous-agent contract |
| `11-ACCEPTANCE-CRITERIA.md` | Definition of Done and release checklist |
| `12-DECISIONS-AND-STATUS.md` | ADR template and project status |

## Non-goals

- No promise of Linux/macOS builds in this delivery.
- No claim that every MongoDB feature is supported merely because a connection succeeds.
- No bundling of database server binaries.
- No release based only on compilation or mock-based tests.
- No silent removal of existing functionality.
