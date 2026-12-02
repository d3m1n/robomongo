# 09 — Implementation Roadmap

Work in phases. Each phase ends with evidence and a maintainer review.

## Phase 0 — Discovery and baseline

Owner: coordinator + repository auditor.

Outputs: complete audit pack, clean build result, test baseline, dependency/license inventory, feature inventory, risk register, ADR draft.

Gate: no broad refactoring until reviewed.

## Phase 1 — Feasibility prototypes

Workstreams:
- modern MongoDB driver vertical slice;
- `mongosh` integration and IPC proof of concept;
- modern Windows build and packaging proof;
- BSON round-trip prototype;
- TLS/auth/URI prototype.

Gate: select architecture with measured evidence. If a preferred approach fails, document alternatives and impact before proceeding.

## Phase 2 — Foundation

- establish pinned toolchain;
- establish CI build;
- upgrade/replace blocking dependencies;
- introduce adapter interfaces;
- add baseline automated tests;
- establish structured logging and secret redaction.

Gate: repeatable clean Windows x64 build and passing baseline tests.

## Phase 3 — Database compatibility

- implement driver adapter;
- implement URI and authentication support;
- implement topology handling;
- implement CRUD and explorer operations;
- implement BSON conversion;
- implement capability detection;
- implement indexes, aggregation, explain, and other audited features.

Gate: compatibility matrix has real integration evidence.

## Phase 4 — Shell modernization

- implement shell adapter;
- implement IPC protocol;
- preserve shell tabs and core UX;
- implement cancellation, history, errors, and startup behavior;
- document parity gaps.

Gate: shell E2E tests on minimum and latest MongoDB versions.

## Phase 5 — Windows productization

- installer/portable packaging;
- settings migration;
- clean Windows 10 and 11 validation;
- application identity and branding configuration;
- dependency/license/SBOM output.

Gate: clean-machine acceptance complete.

## Phase 6 — Release candidate

- freeze scope;
- run full CI matrix;
- run manual exploratory tests;
- triage all defects;
- prepare changelog, notes, checksums, notices;
- create Draft Release.

Gate: maintainer approves release checklist.

## Phase 7 — Public release and maintenance

- publish release;
- verify assets;
- monitor issues;
- establish patch cadence;
- update MongoDB compatibility matrix for each release.

## Suggested agent roles

- Coordinator/architect: owns scope, ADRs, sequencing, merge decisions.
- Repository auditor: maps source and dependencies.
- Database adapter engineer: driver, BSON, URI, topology, commands.
- Shell engineer: `mongosh`, IPC, shell UX.
- Windows build engineer: toolchain, installer, clean-machine tests.
- QA engineer: integration, E2E, compatibility matrix.
- Security/release engineer: dependency audit, CI hardening, SBOM, release gates.

Agents must not independently change shared architecture interfaces without coordinator approval.
